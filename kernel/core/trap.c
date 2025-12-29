/**
 * trap.c - 中断和异常处理
 * 
 * 本文件实现RISC-V的中断和异常处理机制：
 * 1. 中断向量初始化
 * 2. 中断分发和处理
 * 3. 异常处理
 */

#include "types.h"
#include "param.h"
#include "arch/riscv/riscv.h"
#include "lib/printf.h"
#include "proc.h"
#include "syscall.h"
#include "mm/memlayout.h"

// 调试宏
#define TRAP_DEBUG 0

#if TRAP_DEBUG
#define trap_debug(fmt, ...) cprintf("[TRAP] " fmt, ##__VA_ARGS__)
#else
#define trap_debug(fmt, ...) do {} while(0)
#endif

// 外部声明
extern void kernelvec();  // 定义在kernelvec.S中
extern void timervec();   // 机器模式时钟中断向量
extern void uservec();    // 用户态trap入口（trampoline.S）
extern void userret(uint64, uint64); // 返回用户态（trampoline.S）
extern char trampoline[]; // trampoline页起始地址

// 中断处理函数指针数组
typedef void (*interrupt_handler_t)(void);
static interrupt_handler_t interrupt_handlers[16];

// 全局中断计数器（用于测试）
volatile uint64 timer_ticks = 0;

/**
 * 中断系统初始化
 */
void trap_init(void)
{
    cprintf("[TRAP] Initializing trap handling system...\n");
    
    // 1. 设置内核中断向量
    w_stvec((uint64)kernelvec);
    cprintf("  - stvec set to 0x%lx\n", (uint64)kernelvec);
    
    // 2. 初始化中断处理函数数组
    for (int i = 0; i < 16; i++) {
        interrupt_handlers[i] = 0;
    }
    
    cprintf("[TRAP] Trap system initialized\n");
}

/**
 * 注册中断处理函数
 */
void register_interrupt(int irq, interrupt_handler_t handler)
{
    if (irq < 0 || irq >= 16) {
        cprintf("[TRAP] ERROR: Invalid IRQ number %d\n", irq);
        return;
    }
    
    interrupt_handlers[irq] = handler;
    trap_debug("Registered handler for IRQ %d\n", irq);
}

/**
 * 使能特定中断
 */
void enable_interrupt(int irq)
{
    if (irq == IRQ_S_TIMER) {
        // 使能时钟中断
        w_sie(r_sie() | SIE_STIE);
        trap_debug("Enabled timer interrupt\n");
    } else if (irq == IRQ_S_EXT) {
        // 使能外部中断
        w_sie(r_sie() | SIE_SEIE);
        trap_debug("Enabled external interrupt\n");
    } else if (irq == IRQ_S_SOFT) {
        // 使能软件中断
        w_sie(r_sie() | SIE_SSIE);
        trap_debug("Enabled software interrupt\n");
    }
}

/**
 * 禁用特定中断
 */
void disable_interrupt(int irq)
{
    if (irq == IRQ_S_TIMER) {
        w_sie(r_sie() & ~SIE_STIE);
        trap_debug("Disabled timer interrupt\n");
    } else if (irq == IRQ_S_EXT) {
        w_sie(r_sie() & ~SIE_SEIE);
        trap_debug("Disabled external interrupt\n");
    } else if (irq == IRQ_S_SOFT) {
        w_sie(r_sie() & ~SIE_SSIE);
        trap_debug("Disabled software interrupt\n");
    }
}

/**
 * 时钟中断处理函数（默认）
 */
void default_timer_handler(void)
{
    timer_ticks++;
    
    // 每100次时钟中断打印一次
    if (timer_ticks % 100 == 0) {
        trap_debug("Timer interrupt: tick=%lu\n", timer_ticks);
    }
}

/**
 * 处理设备中断
 * 返回值：0=未处理的中断，1=已处理
 */
int devintr(void)
{
    uint64 scause = r_scause();
    
    if ((scause & CAUSE_INTERRUPT) && (scause & 0xff) == IRQ_S_TIMER) {
        // 时钟中断
        trap_debug("Device interrupt: timer (tick=%lu)\n", timer_ticks);
        
        // 调用注册的处理函数
        if (interrupt_handlers[IRQ_S_TIMER]) {
            interrupt_handlers[IRQ_S_TIMER]();
        } else {
            default_timer_handler();
        }
        
        return 1;
    } else if ((scause & CAUSE_INTERRUPT) && (scause & 0xff) == IRQ_S_EXT) {
        // 外部中断
        trap_debug("Device interrupt: external\n");
        
        if (interrupt_handlers[IRQ_S_EXT]) {
            interrupt_handlers[IRQ_S_EXT]();
        }
        
        return 1;
    } else if ((scause & CAUSE_INTERRUPT) && (scause & 0xff) == IRQ_S_SOFT) {
        // 软件中断
        trap_debug("Device interrupt: software\n");
        
        if (interrupt_handlers[IRQ_S_SOFT]) {
            interrupt_handlers[IRQ_S_SOFT]();
        }
        
        // 清除软件中断挂起位
        w_sip(r_sip() & ~2);
        
        return 1;
    }
    
    return 0;  // 未识别的中断
}

/**
 * 内核态中断/异常处理函数
 * 由kernelvec.S调用
 */
void kerneltrap(void)
{
    uint64 sepc = r_sepc();
    uint64 sstatus = r_sstatus();
    uint64 scause = r_scause();
    
    // 检查是否来自内核模式
    if ((sstatus & SSTATUS_SPP) == 0) {
        cprintf("[TRAP] PANIC: kerneltrap not from supervisor mode\n");
        while(1);
    }
    
    // 判断是中断还是异常
    if (scause & CAUSE_INTERRUPT) {
        // 中断处理
        trap_debug("kerneltrap: interrupt, cause=0x%lx\n", scause);
        
        if (devintr() == 0) {
            cprintf("[TRAP] Unknown interrupt: scause=0x%lx\n", scause);
            cprintf("  sepc=0x%lx stval=0x%lx\n", sepc, r_stval());
        }
    } else {
        // 异常处理
        cprintf("[TRAP] Exception in kernel mode!\n");
        cprintf("  scause=0x%lx (", scause);
        
        switch(scause) {
            case CAUSE_INSTRUCTION_MISALIGNED:
                cprintf("instruction address misaligned");
                break;
            case CAUSE_INSTRUCTION_ACCESS_FAULT:
                cprintf("instruction access fault");
                break;
            case CAUSE_ILLEGAL_INSTRUCTION:
                cprintf("illegal instruction");
                break;
            case CAUSE_BREAKPOINT:
                cprintf("breakpoint");
                break;
            case CAUSE_LOAD_MISALIGNED:
                cprintf("load address misaligned");
                break;
            case CAUSE_LOAD_ACCESS_FAULT:
                cprintf("load access fault");
                break;
            case CAUSE_STORE_MISALIGNED:
                cprintf("store address misaligned");
                break;
            case CAUSE_STORE_ACCESS_FAULT:
                cprintf("store access fault");
                break;
            case CAUSE_USER_ECALL:
                cprintf("user ecall");
                break;
            case CAUSE_SUPERVISOR_ECALL:
                cprintf("supervisor ecall");
                break;
            case CAUSE_INSTRUCTION_PAGE_FAULT:
                cprintf("instruction page fault");
                break;
            case CAUSE_LOAD_PAGE_FAULT:
                cprintf("load page fault");
                break;
            case CAUSE_STORE_PAGE_FAULT:
                cprintf("store page fault");
                break;
            default:
                cprintf("unknown");
                break;
        }
        
        cprintf(")\n");
        cprintf("  sepc=0x%lx stval=0x%lx\n", sepc, r_stval());
        
        // 内核异常是致命的
        cprintf("[TRAP] PANIC: kernel exception\n");
        while(1);
    }
    
    // 恢复sepc和sstatus（如果被修改）
    w_sepc(sepc);
    w_sstatus(sstatus);
}

/**
 * 获取当前时钟tick数
 */
uint64 get_timer_ticks(void)
{
    return timer_ticks;
}

/**
 * 用户态陷阱处理函数
 * 处理来自用户态的中断、异常和系统调用
 */
void usertrap(void)
{
    uint64 sepc, sstatus, scause, stval;
    struct proc *p = myproc();
    
    if (p == 0) {
        cprintf("[TRAP] ERROR: usertrap with no process\n");
        while(1);
    }
    
    // 读取CSR寄存器
    sepc = r_sepc();
    sstatus = r_sstatus();
    scause = r_scause();
    stval = r_stval();
    
    // 检查是否确实来自用户模式
    if ((sstatus & SSTATUS_SPP) != 0) {
        cprintf("[TRAP] PANIC: usertrap not from user mode\n");
        while(1);
    }
    
    // 切换到内核trap向量
    w_stvec((uint64)kernelvec);
    
    // 保存用户程序计数器
    p->trapframe->epc = sepc;
    
    // 判断trap原因
    if (scause == CAUSE_USER_ECALL) {
        // 系统调用
        cprintf("[USERTRAP] Syscall from PID=%d, PC=0x%lx, a7=%d\n", 
                p->pid, sepc, (int)p->trapframe->a7);
        
        // ecall指令会将PC保存到sepc，我们需要返回到下一条指令
        p->trapframe->epc += 4;
        
        // 开启中断，允许系统调用过程中被打断
        intr_on();
        
        // 调用系统调用分发器
        syscall();
        
        cprintf("[USERTRAP] Syscall completed, return value: %d\n", 
                (int)p->trapframe->a0);
        
    } else if ((scause & CAUSE_INTERRUPT) && (scause & 0xff) == IRQ_S_TIMER) {
        // 时钟中断
        trap_debug("usertrap: timer interrupt for PID %d\n", p->pid);
        
        // 调用时钟中断处理
        if (interrupt_handlers[IRQ_S_TIMER]) {
            interrupt_handlers[IRQ_S_TIMER]();
        } else {
            default_timer_handler();
        }
        
        // 可能需要调度
        yield();
        
    } else if ((scause & CAUSE_INTERRUPT)) {
        // 其他中断
        trap_debug("usertrap: interrupt %d for PID %d\n", scause & 0xff, p->pid);
        
        if (devintr() == 0) {
            cprintf("[TRAP] Unknown interrupt from user: scause=0x%lx\n", scause);
        }
        
    } else {
        // 异常
        cprintf("[TRAP] Exception in user mode!\n");
        cprintf("  PID=%d, scause=0x%lx (", p->pid, scause);
        
        switch(scause) {
            case CAUSE_INSTRUCTION_MISALIGNED:
                cprintf("instruction address misaligned");
                break;
            case CAUSE_INSTRUCTION_ACCESS_FAULT:
                cprintf("instruction access fault");
                break;
            case CAUSE_ILLEGAL_INSTRUCTION:
                cprintf("illegal instruction");
                break;
            case CAUSE_BREAKPOINT:
                cprintf("breakpoint");
                break;
            case CAUSE_LOAD_MISALIGNED:
                cprintf("load address misaligned");
                break;
            case CAUSE_LOAD_ACCESS_FAULT:
                cprintf("load access fault");
                break;
            case CAUSE_STORE_MISALIGNED:
                cprintf("store address misaligned");
                break;
            case CAUSE_STORE_ACCESS_FAULT:
                cprintf("store access fault");
                break;
            case CAUSE_INSTRUCTION_PAGE_FAULT:
                cprintf("instruction page fault");
                break;
            case CAUSE_LOAD_PAGE_FAULT:
                cprintf("load page fault");
                break;
            case CAUSE_STORE_PAGE_FAULT:
                cprintf("store page fault");
                break;
            default:
                cprintf("unknown");
                break;
        }
        
        cprintf(")\n");
        cprintf("  sepc=0x%lx stval=0x%lx\n", sepc, stval);
        
        // 杀死进程
        p->killed = 1;
    }
    
    // 检查进程是否被杀死
    if (p->killed) {
        exit_process(-1);
    }
    
    // 返回用户态
    usertrapret();
}

/**
 * 返回用户态
 * 设置必要的寄存器并返回到用户代码
 */
void usertrapret(void)
{
    struct proc *p = myproc();
    
    if (p == 0) {
        cprintf("[TRAP] ERROR: usertrapret with no process\n");
        while(1);
    }
    
    // 关闭中断
    intr_off();
    
    // 设置stvec指向trampoline中的uservec
    // 计算uservec在trampoline页中的偏移
    uint64 trampoline_uservec = TRAMPOLINE + ((uint64)uservec - (uint64)trampoline);
    w_stvec(trampoline_uservec);
    
    // 准备trapframe中的值
    p->trapframe->kernel_satp = r_satp();       // 内核页表
    p->trapframe->kernel_sp = p->kstack + KSTACK_SIZE;  // 内核栈顶
    p->trapframe->kernel_trap = (uint64)usertrap;  // trap处理函数
    p->trapframe->kernel_hartid = r_tp();        // CPU ID
    
    // 设置sstatus寄存器
    // SPP=0 (返回用户模式)
    // SPIE=1 (返回后开启中断)
    uint64 sstatus = r_sstatus();
    sstatus &= ~SSTATUS_SPP;  // 清除SPP位，返回用户模式
    sstatus |= SSTATUS_SPIE;   // 设置SPIE，返回后开启中断
    w_sstatus(sstatus);
    
    // 设置sepc为用户程序计数器
    w_sepc(p->trapframe->epc);
    
    // 设置sscratch指向trapframe，uservec需要使用它
    w_sscratch((uint64)p->trapframe);
    
    // 准备用户页表
    uint64 satp = MAKE_SATP(p->pagetable);
    
    cprintf("[USERTRAPRET] Returning to user PID=%d, PC=0x%lx\n", 
            p->pid, p->trapframe->epc);
    
    // 计算userret在trampoline页中的地址
    uint64 trampoline_userret = TRAMPOLINE + ((uint64)userret - (uint64)trampoline);
    
    // 调用userret返回用户态
    // userret不会返回，它会通过sret指令返回到用户态
    ((void (*)(uint64, uint64))trampoline_userret)((uint64)p->trapframe, satp);
}
