#include "types.h"
#include "param.h"
#include "sync/spinlock.h"
#include "arch/riscv/riscv.h"
#include "mm/mmu.h"
#include "proc.h"
#include "lib/printf.h"
#include "mm/pmm.h"

// 全局进程表和CPU表
struct proc proc[NPROC];
struct cpu cpus[NCPU];

// 下一个要分配的进程ID
static int nextpid = 1;
static struct spinlock pid_lock;

// 初始化进程表
void proc_init(void) {
    struct proc *p;
    
    // 初始化pid锁
    initlock(&pid_lock, "nextpid");
    
    // 初始化所有进程结构
    for(p = proc; p < &proc[NPROC]; p++) {
        initlock(&p->lock, "proc");
        p->state = UNUSED;
        p->pid = 0;
        p->parent = 0;
        p->chan = 0;
        p->killed = 0;
        p->xstate = 0;
        p->kstack = 0;
        p->sz = 0;
        p->pagetable = 0;
        p->trapframe = 0;
        p->name[0] = 0;
        p->create_time = 0;
        p->run_time = 0;
        p->switches = 0;
    }
}

// 分配新的进程ID
static int allocpid(void) {
    int pid;
    
    acquire(&pid_lock);
    pid = nextpid;
    nextpid = nextpid + 1;
    release(&pid_lock);
    
    return pid;
}

// 在进程表中查找UNUSED进程槽位并初始化
struct proc* alloc_proc(void) {
    struct proc *p;
    
    // 遍历进程表查找空闲槽位
    for(p = proc; p < &proc[NPROC]; p++) {
        acquire(&p->lock);
        if(p->state == UNUSED) {
            goto found;
        } else {
            release(&p->lock);
        }
    }
    return 0;  // 没有空闲槽位
    
found:
    p->pid = allocpid();
    p->state = USED;
    
    // 分配内核栈
    p->kstack = (uint64)alloc_pages(KSTACK_SIZE / PAGE_SIZE);
    if(p->kstack == 0) {
        p->state = UNUSED;
        release(&p->lock);
        return 0;
    }
    
    // 为trapframe分配一页
    p->trapframe = (struct trapframe*)alloc_page();
    if(p->trapframe == 0) {
        free_page((void*)p->kstack);
        p->kstack = 0;
        p->state = UNUSED;
        release(&p->lock);
        return 0;
    }
    
    // 初始化上下文
    memset(&p->context, 0, sizeof(p->context));
    
    // 初始化时间统计
    p->create_time = r_time();
    p->run_time = 0;
    p->switches = 0;
    
    return p;
}

// 释放进程的资源
void free_proc(struct proc *p) {
    if(p->trapframe)
        free_page((void*)p->trapframe);
    p->trapframe = 0;
    
    if(p->kstack)
        free_page((void*)p->kstack);
    p->kstack = 0;
    
    if(p->pagetable)
        free_pagetable(p->pagetable, 0);
    p->pagetable = 0;
    
    p->sz = 0;
    p->pid = 0;
    p->parent = 0;
    p->name[0] = 0;
    p->chan = 0;
    p->killed = 0;
    p->xstate = 0;
    p->state = UNUSED;
}

// 获取当前CPU
struct cpu* mycpu(void) {
    int id = r_tp();  // 通过tp寄存器获取CPU ID
    if(id >= NCPU) id = 0;
    return &cpus[id];
}

// 获取当前进程
struct proc* myproc(void) {
    struct cpu *c = mycpu();
    return c->proc;
}

// 打印进程表（调试用）
void debug_proc_table(void) {
    static const char *states[] = {
        [UNUSED]   = "unused",
        [USED]     = "used",
        [SLEEPING] = "sleep",
        [RUNNABLE] = "runnable",
        [RUNNING]  = "running",
        [ZOMBIE]   = "zombie"
    };
    
    struct proc *p;
    
    printf("\n=== Process Table ===\n");
    printf("PID\tState\t\tName\t\tSwitches\n");
    printf("---\t-----\t\t----\t\t--------\n");
    
    for(p = proc; p < &proc[NPROC]; p++) {
        if(p->state != UNUSED) {
            printf("%d\t%-10s\t%-12s\t%d\n", 
                   p->pid, 
                   states[p->state], 
                   p->name[0] ? p->name : "(no name)",
                   (int)p->switches);
        }
    }
    printf("\n");
}
