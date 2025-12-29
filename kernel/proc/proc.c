#include "types.h"
#include "param.h"
#include "proc.h"
#include "defs.h"
#include "lib/printf.h"
#include "mm/pmm.h"
#include "mm/vm.h"
#include "mm/memlayout.h"
#include "sync/spinlock.h"
#include "arch/riscv/riscv.h"

// 外部定义的用户初始程序（位于 proc/initcode.S）
extern unsigned char initcode[];
extern unsigned char initcode_end[];


// 全局进程表和CPU表
struct proc proc[NPROC];
struct cpu cpus[NCPU];

// 下一个要分配的进程ID
static int nextpid = 1;
static struct spinlock pid_lock;

// 初始化进程表
void proc_init(void) {
    struct proc *p;
    struct cpu *c;
    
    // 初始化CPU结构
    for(c = cpus; c < &cpus[NCPU]; c++) {
        c->proc = 0;           // 没有运行中的进程
        c->noff = 0;           // 中断计数器
        c->intena = 0;         // 中断使能状态
    }
    
    // 初始化pid锁
    initlock(&pid_lock, "nextpid");
    
    // 初始化所有进程结构
    for(p = proc; p < &proc[NPROC]; p++) {
        initlock(&p->lock, "proc");
        p->state = UNUSED;
        p->pid = 0;
        p->parent = 0;
        p->sibling_next = 0;
        p->child_first = 0;
        p->chan = 0;
        p->killed = 0;
        p->xstate = 0;
        p->kstack = 0;
        p->sz = 0;
        p->pagetable = 0;
        p->trapframe = 0;
        p->name[0] = 0;
        p->priority = PRIO_DEFAULT;
        p->base_priority = PRIO_DEFAULT;
        p->nice = 0;
        p->time_slice = 10;  // 默认10个时间单位
        p->time_used = 0;
        p->queue_level = 0;
        p->create_time = 0;
        p->run_time = 0;
        p->sleep_time = 0;
        p->switches = 0;
        p->last_run_time = 0;
        p->max_mem = 0;
        p->max_cpu_time = 0;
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
    // 栈是向下增长的，所以kstack指向栈底，栈顶=kstack + KSTACK_SIZE
    
    // 为trapframe分配一页
    p->trapframe = (struct trapframe*)alloc_page();
    if(p->trapframe == 0) {
        free_page((void*)p->kstack);
        p->kstack = 0;
        p->state = UNUSED;
        release(&p->lock);
        return 0;
    }
    
    // 初始化上下文，使得第一次切换时跳到forkret
    memset(&p->context, 0, sizeof(p->context));
    
    // 初始化调度信息
    p->priority = PRIO_DEFAULT;
    p->base_priority = PRIO_DEFAULT;
    p->nice = 0;
    p->time_slice = 10;  // 默认10个时间单位
    p->time_used = 0;
    p->queue_level = 0;
    
    // 初始化父子关系
    p->sibling_next = 0;
    p->child_first = 0;
    
    // 初始化时间统计
    p->create_time = r_time();
    p->run_time = 0;
    p->sleep_time = 0;
    p->switches = 0;
    p->last_run_time = 0;
    
    // 初始化资源限制
    p->max_mem = 0;  // 0表示无限制
    p->max_cpu_time = 0;
    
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
// 必须在持有进程锁的情况下调用
struct proc* myproc(void) {
    struct cpu *c = mycpu();
    return c->proc;
}

// 内核线程的入口点
static void forkret(void) {
    // 第一次调度时会到这里
    struct proc *p = myproc();
    
    // 释放进程锁
    release(&p->lock);
    
    // 如果是用户进程，返回用户态
    if(p->pagetable != 0) {
        usertrapret();  // 返回用户态，不会返回
    }
    
    // 如果是内核线程且有入口函数，执行它
    if(p->trapframe && p->trapframe->epc) {
        void (*entry)(void) = (void (*)(void))p->trapframe->epc;
        entry();
    }
    
    // 进程执行完毕，退出
    exit_process(0);
}

// 创建新进程
// entry: 进程入口函数
// name: 进程名称
int create_process(void (*entry)(void), char *name) {
    struct proc *p;
    
    // 分配进程结构
    p = alloc_proc();
    if(p == 0) {
        return -1;
    }
    
    // 设置进程名
    if(name) {
        int i;
        for(i = 0; i < sizeof(p->name)-1 && name[i]; i++) {
            p->name[i] = name[i];
        }
        p->name[i] = 0;
    }
    
    // 设置入口地址到trapframe
    p->trapframe->epc = (uint64)entry;
    
    // 初始化上下文，设置返回地址为forkret
    p->context.ra = (uint64)forkret;
    p->context.sp = p->kstack + KSTACK_SIZE;  // 栈顶
    
    // 设置为可运行状态
    p->state = RUNNABLE;
    
    int pid = p->pid;
    release(&p->lock);
    
    return pid;
}

// fork系统调用 - 复制当前进程
int fork_process(void) {
    struct proc *np;  // 新进程
    struct proc *p = myproc();  // 当前进程
    
    if(p == 0)
        return -1;
    
    // 分配进程结构
    np = alloc_proc();
    if(np == 0) {
        return -1;
    }
    
    // 复制父进程的内存空间（如果有页表）
    if(p->pagetable) {
        np->pagetable = copy_pagetable(p->pagetable, p->sz);
        if(np->pagetable == 0) {
            free_proc(np);
            release(&np->lock);
            return -1;
        }
        np->sz = p->sz;
    }
    
    // 复制trapframe
    *np->trapframe = *p->trapframe;
    
    // 设置fork的返回值：子进程返回0
    np->trapframe->a0 = 0;
    
    // 复制进程名
    for(int i = 0; i < sizeof(p->name); i++) {
        np->name[i] = p->name[i];
    }
    
    // 复制优先级等调度信息
    np->priority = p->priority;
    np->base_priority = p->base_priority;
    np->nice = p->nice;
    np->time_slice = p->time_slice;
    
    // 设置父子关系
    np->parent = p;
    
    // 将子进程加入父进程的子进程链表
    acquire(&p->lock);
    np->sibling_next = p->child_first;
    p->child_first = np;
    release(&p->lock);
    
    // 初始化上下文
    np->context.ra = (uint64)forkret;
    np->context.sp = np->kstack + KSTACK_SIZE;
    
    // 设置为可运行状态
    np->state = RUNNABLE;
    
    int pid = np->pid;
    release(&np->lock);
    
    // 父进程返回子进程PID
    return pid;
}

// 终止当前进程
void exit_process(int status) {
    struct proc *p = myproc();
    
    if(p == 0)
        panic("exit_process: no current process");
    
    acquire(&p->lock);
    
    p->xstate = status;
    p->state = ZOMBIE;
    
    // 唤醒可能在等待的父进程
    wakeup(p->parent);
    
    // 跳转到调度器，永不返回
    sched();
    panic("exit_process: should not return");
}

// 等待子进程退出
int wait_process(int *status) {
    struct proc *p;
    struct proc *np = myproc();
    int havekids;
    int pid;
    
    acquire(&np->lock);
    
    for(;;) {
        // 扫描进程表查找子进程
        havekids = 0;
        for(p = proc; p < &proc[NPROC]; p++) {
            if(p->parent == np) {
                acquire(&p->lock);
                havekids = 1;
                if(p->state == ZOMBIE) {
                    // 找到已退出的子进程
                    pid = p->pid;
                    if(status != 0)
                        *status = p->xstate;
                    free_proc(p);
                    release(&p->lock);
                    release(&np->lock);
                    return pid;
                }
                release(&p->lock);
            }
        }
        
        // 没有子进程
        if(!havekids) {
            release(&np->lock);
            return -1;
        }
        
        // 等待子进程退出
        sleep(np, &np->lock);
    }
}

// 等待特定的子进程
int waitpid_process(int pid, int *status) {
    struct proc *p;
    struct proc *np = myproc();
    
    if(pid <= 0)
        return wait_process(status);
    
    acquire(&np->lock);
    
    for(;;) {
        // 查找指定的子进程
        int found = 0;
        for(p = proc; p < &proc[NPROC]; p++) {
            if(p->parent == np && p->pid == pid) {
                acquire(&p->lock);
                found = 1;
                if(p->state == ZOMBIE) {
                    // 子进程已退出
                    if(status != 0)
                        *status = p->xstate;
                    free_proc(p);
                    release(&p->lock);
                    release(&np->lock);
                    return pid;
                }
                release(&p->lock);
                break;
            }
        }
        
        // 没有找到该子进程
        if(!found) {
            release(&np->lock);
            return -1;
        }
        
        // 等待子进程退出
        sleep(np, &np->lock);
    }
}

// 根据PID查找进程
struct proc* find_proc(int pid) {
    struct proc *p;
    
    for(p = proc; p < &proc[NPROC]; p++) {
        acquire(&p->lock);
        if(p->pid == pid) {
            release(&p->lock);
            return p;
        }
        release(&p->lock);
    }
    
    return 0;
}

// 调整进程内存大小
// n > 0: 增加n字节
// n < 0: 减少n字节
// 返回新的大小，失败返回0
uint64 growproc(int n) {
    struct proc *p = myproc();
    uint64 sz;
    
    if(p == 0)
        return 0;
    
    sz = p->sz;
    
    if(n > 0) {
        // 增加内存
        uint64 newsz = sz + n;
        newsz = PGROUNDUP(newsz);
        
        // 为新增的页面建立映射
        for(uint64 a = PGROUNDUP(sz); a < newsz; a += PGSIZE) {
            void *mem = alloc_page();
            if(mem == 0) {
                // 分配失败，释放已分配的页面
                for(uint64 b = PGROUNDUP(sz); b < a; b += PGSIZE) {
                    unmap_page(p->pagetable, b);
                }
                return 0;
            }
            
            memset(mem, 0, PGSIZE);
            
            if(map_page(p->pagetable, a, (uint64)mem, PTE_USER_RW) < 0) {
                free_page(mem);
                // 释放已分配的页面
                for(uint64 b = PGROUNDUP(sz); b < a; b += PGSIZE) {
                    unmap_page(p->pagetable, b);
                }
                return 0;
            }
        }
        
        p->sz = newsz;
        return newsz;
        
    } else if(n < 0) {
        // 减少内存
        uint64 newsz = sz + n;  // n是负数
        if(newsz < 0)
            newsz = 0;
        
        newsz = PGROUNDUP(newsz);
        
        // 释放不再需要的页面
        for(uint64 a = newsz; a < PGROUNDUP(sz); a += PGSIZE) {
            pte_t *pte = walk_lookup(p->pagetable, a);
            if(pte && (*pte & PTE_V)) {
                uint64 pa = PTE2PA(*pte);
                free_page((void*)pa);
                *pte = 0;
            }
        }
        
        p->sz = newsz;
        return newsz;
    }
    
    return sz;
}

// 杀死进程
int kill_process(int pid) {
    struct proc *p;
    
    for(p = proc; p < &proc[NPROC]; p++) {
        acquire(&p->lock);
        if(p->pid == pid) {
            p->killed = 1;
            // 如果进程在睡眠，唤醒它
            if(p->state == SLEEPING)
                p->state = RUNNABLE;
            release(&p->lock);
            return 0;
        }
        release(&p->lock);
    }
    return -1;
}

// 设置进程优先级
void set_priority(int priority) {
    struct proc *p = myproc();
    if(p == 0)
        return;
    
    acquire(&p->lock);
    if(priority < PRIO_MIN)
        priority = PRIO_MIN;
    if(priority > PRIO_MAX)
        priority = PRIO_MAX;
    
    p->priority = priority;
    p->base_priority = priority;
    release(&p->lock);
}

// 获取进程优先级
int get_priority(void) {
    struct proc *p = myproc();
    if(p == 0)
        return -1;
    
    int prio;
    acquire(&p->lock);
    prio = p->priority;
    release(&p->lock);
    return prio;
}

// 主动让出CPU
void yield(void) {
    struct proc *p = myproc();
    acquire(&p->lock);
    p->state = RUNNABLE;
    sched();
    release(&p->lock);
}

// 切换到调度器
// 必须持有进程锁，且中断必须关闭
void sched(void) {
    struct proc *p = myproc();
    struct cpu *c = mycpu();
    
    // 检查是否持有锁（简化检查）
    // if(!spin_trylock(&p->lock))
    //     panic("sched: proc not locked");
    // if(c->noff != 1)
    //     panic("sched: locks held");
    if(p->state == RUNNING)
        panic("sched: running");
    if(intr_get())
        panic("sched: interruptible");
    
    // 增加上下文切换计数
    p->switches++;
    
    // 切换到调度器上下文
    swtch(&p->context, &c->context);
}

// 调度器主循环（每个CPU一个）
void scheduler(void) {
    struct proc *p;
    struct cpu *c = mycpu();
    
    cprintf("[SCHEDULER] Starting scheduler loop...\n");
    c->proc = 0;
    for(;;) {
        // 开启中断，允许设备中断
        intr_on();
        
        // 遍历进程表，寻找RUNNABLE进程
        for(p = proc; p < &proc[NPROC]; p++) {
            acquire(&p->lock);
            if(p->state == RUNNABLE) {
                // 找到可运行进程，切换过去
                p->state = RUNNING;
                c->proc = p;
                
                // 切换到进程上下文
                swtch(&c->context, &p->context);
                
                // 当进程让出CPU时会返回到这里
                c->proc = 0;
            }
            release(&p->lock);
        }
    }
}

// 进程睡眠，等待条件满足
// chan: 等待通道
// lk: 必须持有的锁（会在睡眠时释放，醒来后重新获取）
void sleep(void *chan, struct spinlock *lk) {
    struct proc *p = myproc();
    
    if(p == 0)
        panic("sleep: no current process");
    
    // 必须先获取进程锁，再释放lk，避免唤醒丢失
    acquire(&p->lock);
    release(lk);
    
    // 记录等待通道并进入睡眠
    p->chan = chan;
    p->state = SLEEPING;
    
    // 切换到调度器
    sched();
    
    // 醒来后清除等待通道
    p->chan = 0;
    
    // 重新获取原来的锁
    release(&p->lock);
    acquire(lk);
}

// 唤醒在chan上等待的所有进程
void wakeup(void *chan) {
    struct proc *p;
    
    for(p = proc; p < &proc[NPROC]; p++) {
        if(p != myproc()) {
            acquire(&p->lock);
            if(p->state == SLEEPING && p->chan == chan) {
                p->state = RUNNABLE;
            }
            release(&p->lock);
        }
    }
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

// ==================== 用户进程初始化 ====================

/**
 * userinit - 创建第一个用户进程
 * 这是系统中第一个运行在用户态的进程
 */
int userinit(void) {
    struct proc *p;
    uint64 init_sz;
    
    cprintf("\n[USERINIT] Creating first user process...\n");
    
    // 计算initcode大小
    init_sz = (uint64)(initcode_end - initcode);
    
    // 分配进程结构
    p = alloc_proc();
    if(p == 0) {
        cprintf("[USERINIT] ERROR: Failed to allocate process\n");
        return -1;
    }
    
    // 设置进程名
    int i;
    for(i = 0; i < sizeof(p->name)-1 && "initcode"[i]; i++) {
        p->name[i] = "initcode"[i];
    }
    p->name[i] = '\0';
    
    // 创建用户页表
    p->pagetable = create_pagetable();
    if(p->pagetable == 0) {
        cprintf("[USERINIT] ERROR: Failed to create pagetable\n");
        free_proc(p);
        release(&p->lock);
        return -1;
    }
    
    // 映射trampoline页（必须在最高页）
    // trampoline 是代码段，需要对齐到页边界
    uint64 trampoline_pa = PGROUNDDOWN((uint64)trampoline);
    cprintf("[USERINIT] Trampoline symbol at 0x%lx, aligned PA=0x%lx\n", 
            (uint64)trampoline, trampoline_pa);
    
    if(map_page(p->pagetable, TRAMPOLINE, trampoline_pa, PTE_R | PTE_X) != 0) {
        cprintf("[USERINIT] ERROR: Failed to map trampoline\n");
        destroy_pagetable(p->pagetable);
        free_proc(p);
        release(&p->lock);
        return -1;
    }
    
    // 映射trapframe页
    if(map_page(p->pagetable, TRAPFRAME, (uint64)p->trapframe, PTE_R | PTE_W) != 0) {
        cprintf("[USERINIT] ERROR: Failed to map trapframe\n");
        destroy_pagetable(p->pagetable);
        free_proc(p);
        release(&p->lock);
        return -1;
    }
    
    // 为用户代码分配一页内存（VA=0x0000）
    char *mem = (char*)alloc_page();
    if(mem == 0) {
        cprintf("[USERINIT] ERROR: Failed to allocate user memory\n");
        destroy_pagetable(p->pagetable);
        free_proc(p);
        release(&p->lock);
        return -1;
    }
    memset(mem, 0, PGSIZE);
    
    // 复制initcode到用户内存
    if(init_sz > PGSIZE) {
        cprintf("[USERINIT] ERROR: initcode too large (%lu bytes)\n", init_sz);
        free_page(mem);
        destroy_pagetable(p->pagetable);
        free_proc(p);
        release(&p->lock);
        return -1;
    }
    memmove(mem, initcode, init_sz);
    
    // 映射用户代码页
    if(map_page(p->pagetable, 0, (uint64)mem, PTE_R | PTE_W | PTE_X | PTE_U) != 0) {
        cprintf("[USERINIT] ERROR: Failed to map user code page\n");
        free_page(mem);
        destroy_pagetable(p->pagetable);
        free_proc(p);
        release(&p->lock);
        return -1;
    }
    
    p->sz = PGSIZE;
    
    // 初始化trapframe
    memset(p->trapframe, 0, sizeof(*p->trapframe));
    p->trapframe->epc = 0;          // 用户代码从0x0开始
    p->trapframe->sp = PGSIZE;      // 用户栈从页顶部开始
    
    // 设置上下文
    p->context.ra = (uint64)forkret;
    p->context.sp = p->kstack + KSTACK_SIZE;
    
    // 设置为可运行
    p->state = RUNNABLE;
    
    int pid = p->pid;
    release(&p->lock);
    
    cprintf("[USERINIT] Created user process PID=%d\n", pid);
    cprintf("[USERINIT] - User code at VA=0x0, PA=0x%lx (size=%lu)\n", (uint64)mem, init_sz);
    cprintf("[USERINIT] - Trampoline at VA=0x%lx\n", TRAMPOLINE);
    cprintf("[USERINIT] - Trapframe at VA=0x%lx, PA=0x%lx\n", TRAPFRAME, (uint64)p->trapframe);
    cprintf("[USERINIT] - User stack top at VA=0x%lx\n", (uint64)p->trapframe->sp);
    
    return pid;
}
