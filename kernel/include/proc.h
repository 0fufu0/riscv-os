#ifndef _PROC_H_
#define _PROC_H_

#include "types.h"
#include "param.h"
#include "mm/mmu.h"
#include "sync/spinlock.h"
#include "arch/riscv/riscv.h"

// 前向声明
struct file;
struct inode;

#define NOFILE 16  // 每个进程最大打开文件数

// 进程状态枚举
enum procstate {
    UNUSED,    // 未使用
    USED,      // 已分配但未初始化
    SLEEPING,  // 睡眠中
    RUNNABLE,  // 可运行
    RUNNING,   // 运行中
    ZOMBIE     // 僵尸状态
};

// 保存寄存器上下文，用于进程切换
// 根据RISC-V调用约定，只需保存被调用者保存的寄存器(callee-saved)
struct context {
    uint64 ra;  // 返回地址寄存器
    uint64 sp;  // 栈指针寄存器
    // 被调用者保存的寄存器 (s0-s11)
    uint64 s0;
    uint64 s1;
    uint64 s2;
    uint64 s3;
    uint64 s4;
    uint64 s5;
    uint64 s6;
    uint64 s7;
    uint64 s8;
    uint64 s9;
    uint64 s10;
    uint64 s11;
};

// Trapframe：中断/异常时保存的寄存器状态
// 用于用户态到内核态的切换
struct trapframe {
    /*   0 */ uint64 kernel_satp;   // 内核页表
    /*   8 */ uint64 kernel_sp;     // 内核栈顶
    /*  16 */ uint64 kernel_trap;   // usertrap()地址
    /*  24 */ uint64 epc;            // 保存的用户程序计数器
    /*  32 */ uint64 kernel_hartid;  // 保存的内核tp
    /*  40 */ uint64 ra;
    /*  48 */ uint64 sp;
    /*  56 */ uint64 gp;
    /*  64 */ uint64 tp;
    /*  72 */ uint64 t0;
    /*  80 */ uint64 t1;
    /*  88 */ uint64 t2;
    /*  96 */ uint64 s0;
    /* 104 */ uint64 s1;
    /* 112 */ uint64 a0;
    /* 120 */ uint64 a1;
    /* 128 */ uint64 a2;
    /* 136 */ uint64 a3;
    /* 144 */ uint64 a4;
    /* 152 */ uint64 a5;
    /* 160 */ uint64 a6;
    /* 168 */ uint64 a7;
    /* 176 */ uint64 s2;
    /* 184 */ uint64 s3;
    /* 192 */ uint64 s4;
    /* 200 */ uint64 s5;
    /* 208 */ uint64 s6;
    /* 216 */ uint64 s7;
    /* 224 */ uint64 s8;
    /* 232 */ uint64 s9;
    /* 240 */ uint64 s10;
    /* 248 */ uint64 s11;
    /* 256 */ uint64 t3;
    /* 264 */ uint64 t4;
    /* 272 */ uint64 t5;
    /* 280 */ uint64 t6;
};

// 每个CPU的状态信息
struct cpu {
    struct proc *proc;          // 当前CPU运行的进程
    struct context context;     // 调度器上下文
    int noff;                   // 关中断深度
    int intena;                 // 进入调度前是否开启中断
};

// 进程优先级定义
#define PRIO_MAX 10           // 最高优先级
#define PRIO_MIN 0            // 最低优先级
#define PRIO_DEFAULT 5        // 默认优先级

// 进程结构体
struct proc {
    struct spinlock lock;       // 保护进程状态的锁
    
    enum procstate state;       // 进程状态
    void *chan;                 // 如果非0，则在chan上睡眠
    int killed;                 // 如果非0，则已被杀死
    int xstate;                 // 退出状态码
    int pid;                    // 进程ID
    
    // 父子关系
    struct proc *parent;        // 父进程
    struct proc *sibling_next;  // 下一个兄弟进程
    struct proc *child_first;   // 第一个子进程
    
    // 内存管理
    pagetable_t pagetable;      // 用户页表
    uint64 sz;                  // 进程内存大小（字节）
    uint64 kstack;              // 内核栈底地址
    struct trapframe *trapframe; // 用户态trap帧
    
    // 上下文切换
    struct context context;     // 调度上下文
    
    // 进程名称
    char name[16];              // 进程名
    
    // 文件系统
    struct file *ofile[NOFILE]; // 打开的文件
    struct inode *cwd;          // 当前工作目录
    
    // 调度信息
    int priority;               // 当前优先级 (0-10)
    int base_priority;          // 基础优先级
    int nice;                   // nice值 (-20到19)
    uint64 time_slice;          // 时间片大小
    uint64 time_used;           // 已使用的时间片
    int queue_level;            // 多级反馈队列层级
    
    // 统计信息
    uint64 create_time;         // 创建时间
    uint64 run_time;            // 总运行时间
    uint64 sleep_time;          // 总睡眠时间
    uint64 switches;            // 上下文切换次数
    uint64 last_run_time;       // 上次运行时间戳
    
    // 资源限制
    uint64 max_mem;             // 最大内存限制
    uint64 max_cpu_time;        // 最大CPU时间
};

// 全局变量声明
extern struct proc proc[NPROC];  // 进程表
extern struct cpu cpus[NCPU];    // CPU表

// 进程管理函数
void proc_init(void);                          // 初始化进程表
struct proc* alloc_proc(void);                 // 分配进程结构
void free_proc(struct proc *p);                // 释放进程资源
int create_process(void (*entry)(void), char *name); // 创建新进程
int fork_process(void);                        // fork系统调用
void exit_process(int status);                 // 终止当前进程
int wait_process(int *status);                 // 等待子进程
int waitpid_process(int pid, int *status);     // 等待特定子进程
int kill_process(int pid);                     // 杀死进程
struct proc* myproc(void);                     // 返回当前进程
struct cpu* mycpu(void);                       // 返回当前CPU
struct proc* find_proc(int pid);               // 根据PID查找进程
void set_priority(int priority);               // 设置进程优先级
int get_priority(void);                        // 获取进程优先级
uint64 growproc(int n);                         // 调整进程内存大小
int userinit(void);                            // 创建第一个用户进程

// 调度相关函数
void scheduler(void) __attribute__((noreturn)); // 调度器主循环
void sched(void);                               // 进程切换到调度器
void yield(void);                               // 主动让出CPU
extern void swtch(struct context*, struct context*); // 上下文切换(汇编实现)

// 同步原语
void sleep(void *chan, struct spinlock *lk);   // 睡眠
void wakeup(void *chan);                        // 唤醒

// 进程调试
void debug_proc_table(void);                    // 打印进程表

// 内核栈大小
#define KSTACK_SIZE (4 * PAGE_SIZE)  // 16KB内核栈

#endif // _PROC_H_
