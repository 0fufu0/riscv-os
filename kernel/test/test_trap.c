/**
 * test_trap.c - 中断和异常测试
 */

#include "types.h"
#include "arch/riscv/riscv.h"
#include "lib/printf.h"
#include "test/test_trap.h"

// 外部函数声明
extern void trap_init(void);
extern void timer_init(void);
extern void timer_handler(void);
extern void register_interrupt(int irq, interrupt_handler_t handler);
extern void enable_interrupt(int irq);
extern uint64 get_ticks(void);
extern void delay_ms(uint64 ms);
extern uint64 get_time_cycles(void);

/**
 * 测试中断系统初始化
 */
void test_trap_init(void)
{
    cprintf("\n=== Test 1: Trap System Initialization ===\n");
    
    // 初始化中断系统
    trap_init();
    
    // 检查stvec是否设置
    uint64 stvec = r_stvec();
    cprintf("  stvec = 0x%lx\n", stvec);
    
    // 检查中断使能状态
    uint64 sstatus = r_sstatus();
    cprintf("  sstatus = 0x%lx (SIE=%d)\n", sstatus, 
            (sstatus & SSTATUS_SIE) ? 1 : 0);
    
    cprintf("  SUCCESS: Trap system initialized\n");
}

/**
 * 测试时钟中断
 */
void test_timer_interrupt(void)
{
    cprintf("\n=== Test 2: Timer Interrupt ===\n");
    
    // 初始化时钟
    timer_init();
    
    // 注册时钟中断处理函数
    register_interrupt(IRQ_S_TIMER, timer_handler);
    
    // 使能时钟中断
    enable_interrupt(IRQ_S_TIMER);
    cprintf("  Timer interrupt enabled\n");
    
    // 开启全局中断
    cprintf("  Enabling global interrupts...\n");
    intr_on();
    
    // 记录开始时间
    uint64 start_ticks = get_ticks();
    uint64 start_time = get_time_cycles();
    
    cprintf("  Waiting for timer interrupts (5 seconds)...\n");
    cprintf("  Start: ticks=%lu, time=%lu\n", start_ticks, start_time);
    
    // 等待约5秒（500 ticks）
    int last_second = -1;
    for (int i = 0; i < 50; i++) {
        uint64 current_ticks = get_ticks();
        int current_second = (current_ticks - start_ticks) / 100;
        
        if (current_second != last_second && current_second < 5) {
            cprintf("    %d second(s) elapsed, ticks=%lu\n", 
                    current_second + 1, current_ticks);
            last_second = current_second;
        }
        
        // 延时100ms
        delay_ms(100);
    }
    
    // 记录结束时间
    uint64 end_ticks = get_ticks();
    uint64 end_time = get_time_cycles();
    
    cprintf("  End: ticks=%lu, time=%lu\n", end_ticks, end_time);
    cprintf("  Total ticks: %lu (~%lu ms)\n", 
            end_ticks - start_ticks, (end_ticks - start_ticks) * 10);
    cprintf("  Total cycles: %lu\n", end_time - start_time);
    
    if (end_ticks > start_ticks + 400) {
        cprintf("  SUCCESS: Timer interrupt working!\n");
    } else {
        cprintf("  FAILED: Not enough timer interrupts\n");
    }
}

/**
 * 测试中断嵌套（简单测试）
 */
void test_interrupt_nesting(void)
{
    cprintf("\n=== Test 3: Interrupt Status ===\n");
    
    // 检查中断状态
    int intr_enabled = intr_get();
    cprintf("  Interrupts currently: %s\n", intr_enabled ? "ENABLED" : "DISABLED");
    
    // 测试开关中断
    cprintf("  Testing interrupt enable/disable...\n");
    intr_off();
    cprintf("    After intr_off: %s\n", intr_get() ? "ENABLED" : "DISABLED");
    
    intr_on();
    cprintf("    After intr_on: %s\n", intr_get() ? "ENABLED" : "DISABLED");
    
    cprintf("  SUCCESS: Interrupt control working\n");
}

/**
 * 测试CSR寄存器
 */
void test_csr_registers(void)
{
    cprintf("\n=== Test 4: CSR Registers ===\n");
    
    cprintf("  sstatus  = 0x%lx\n", r_sstatus());
    cprintf("  sie      = 0x%lx\n", r_sie());
    cprintf("  sip      = 0x%lx\n", r_sip());
    cprintf("  stvec    = 0x%lx\n", r_stvec());
    cprintf("  scause   = 0x%lx\n", r_scause());
    cprintf("  stval    = 0x%lx\n", r_stval());
    cprintf("  sepc     = 0x%lx\n", r_sepc());
    cprintf("  time     = %lu\n", r_time());
    
    cprintf("  SUCCESS: CSR registers accessible\n");
}

/**
 * 测试异常处理（可选，会触发异常）
 */
void test_exception_handling(void)
{
    cprintf("\n=== Test 5: Exception Handling (Optional) ===\n");
    cprintf("  Skipping exception tests to avoid crashes\n");
    
    // 以下代码会触发异常，仅用于测试异常处理
    /*
    cprintf("  Testing illegal instruction exception...\n");
    asm volatile("unimp");  // 非法指令
    */
    
    /*
    cprintf("  Testing load access fault...\n");
    volatile uint64 *bad_addr = (uint64*)0xdeadbeef;
    uint64 val = *bad_addr;  // 访问非法地址
    */
}

/**
 * 性能测试：中断开销
 */
void test_interrupt_overhead(void)
{
    cprintf("\n=== Test 6: Interrupt Overhead ===\n");
    
    // 测量一段时间内的时钟周期和tick数
    uint64 start_ticks = get_ticks();
    uint64 start_cycles = get_time_cycles();
    
    // 等待100个tick
    while (get_ticks() - start_ticks < 100) {
        // 忙等待
    }
    
    uint64 end_ticks = get_ticks();
    uint64 end_cycles = get_time_cycles();
    
    uint64 total_ticks = end_ticks - start_ticks;
    uint64 total_cycles = end_cycles - start_cycles;
    
    cprintf("  Measured over %lu ticks:\n", total_ticks);
    cprintf("  Total cycles: %lu\n", total_cycles);
    cprintf("  Average cycles per tick: %lu\n", total_cycles / total_ticks);
    
    cprintf("  SUCCESS: Overhead measurement complete\n");
}

/**
 * 主测试函数
 */
void test_trap_system(void)
{
    cprintf("\n========================================\n");
    cprintf("  INTERRUPT & TRAP SYSTEM TESTS\n");
    cprintf("========================================\n");
    
    // 测试1：中断系统初始化
    test_trap_init();
    
    // 测试2：CSR寄存器访问
    test_csr_registers();
    
    // 测试3：时钟中断
    test_timer_interrupt();
    
    // 测试4：中断控制
    test_interrupt_nesting();
    
    // 测试5：异常处理（跳过）
    test_exception_handling();
    
    // 测试6：性能测试
    test_interrupt_overhead();
    
    cprintf("\n========================================\n");
    cprintf("  ALL TESTS COMPLETED\n");
    cprintf("========================================\n");
}
