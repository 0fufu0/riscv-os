# 实验5：进程管理与调度

## 实验概述

本实验实现了完整的进程管理与调度系统，包括进程创建、fork机制、多种调度算法和同步原语。通过本实验，你将深入理解操作系统如何管理和调度进程。

## 一、实验目标

1. **理解进程抽象**
   - 进程结构体的设计与实现
   - 进程状态转换机制
   - 进程生命周期管理

2. **掌握进程创建机制**
   - allocproc()函数的实现
   - fork()系统调用的实现
   - 内存空间的复制

3. **实现上下文切换**
   - 寄存器保存与恢复
   - 栈的切换机制
   - swtch()汇编函数

4. **实现多种调度算法**
   - 轮转调度(Round Robin)
   - 优先级调度(Priority Scheduling)
   - 多级反馈队列(MLFQ)
   - 简化版CFS

5. **实现进程同步原语**
   - 信号量(Semaphore)
   - 条件变量(Condition Variable)
   - 读写锁(Read-Write Lock)

## 二、核心数据结构

### 2.1 进程控制块(PCB)

```c
struct proc {
    struct spinlock lock;       // 保护进程状态的锁
    
    // 基本状态
    enum procstate state;       // UNUSED/USED/RUNNABLE/RUNNING/SLEEPING/ZOMBIE
    void *chan;                 // 睡眠通道
    int killed;                 // 是否被杀死
    int xstate;                 // 退出状态码
    int pid;                    // 进程ID
    
    // 父子关系
    struct proc *parent;        // 父进程
    struct proc *sibling_next;  // 兄弟进程链表
    struct proc *child_first;   // 子进程链表头
    
    // 内存管理
    pagetable_t pagetable;      // 用户页表
    uint64 sz;                  // 进程内存大小
    uint64 kstack;              // 内核栈地址
    struct trapframe *trapframe; // 用户态trap帧
    
    // 上下文切换
    struct context context;     // 调度上下文
    
    // 调度信息
    int priority;               // 当前优先级(0-10)
    int base_priority;          // 基础优先级
    int nice;                   // nice值(-20到19)
    uint64 time_slice;          // 时间片大小
    uint64 time_used;           // 已使用时间片
    int queue_level;            // MLFQ队列层级
    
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
```

**设计要点：**
1. **状态管理**：使用锁保护进程状态，防止竞态条件
2. **父子关系**：使用链表组织进程树，方便wait()实现
3. **调度信息**：支持多种调度算法的参数
4. **统计信息**：用于性能分析和调试

### 2.2 进程状态转换

```
UNUSED → USED → RUNNABLE → RUNNING → ZOMBIE
            ↓         ↑         ↓
            └────→ SLEEPING ←──┘
```

**状态说明：**
- **UNUSED**: 进程槽位未使用
- **USED**: 已分配但未完全初始化
- **RUNNABLE**: 就绪，等待调度
- **RUNNING**: 正在运行
- **SLEEPING**: 等待某个事件（在chan上睡眠）
- **ZOMBIE**: 已退出但父进程未回收

### 2.3 上下文结构

```c
struct context {
    uint64 ra;      // 返回地址
    uint64 sp;      // 栈指针
    uint64 s0-s11;  // 被调用者保存的寄存器
};
```

**为什么只保存这些寄存器？**
- 根据RISC-V调用约定，调用者保存寄存器(a0-a7, t0-t6)已由调用者保存
- 只需保存被调用者保存寄存器(ra, sp, s0-s11)
- 减少上下文切换开销

## 三、核心功能实现

### 3.1 进程创建(allocproc)

**实现步骤：**
1. 遍历进程表查找UNUSED槽位
2. 分配唯一的PID
3. 分配内核栈(16KB)
4. 分配trapframe(一页)
5. 初始化进程状态和统计信息

**关键代码：**
```c
struct proc* alloc_proc(void) {
    struct proc *p;
    
    // 1. 查找空闲槽位
    for(p = proc; p < &proc[NPROC]; p++) {
        acquire(&p->lock);
        if(p->state == UNUSED) {
            goto found;
        }
        release(&p->lock);
    }
    return 0;  // 进程表满
    
found:
    // 2. 分配PID
    p->pid = allocpid();
    p->state = USED;
    
    // 3. 分配内核栈
    p->kstack = (uint64)alloc_pages(KSTACK_SIZE / PAGE_SIZE);
    
    // 4. 分配trapframe
    p->trapframe = (struct trapframe*)alloc_page();
    
    // 5. 初始化调度信息
    p->priority = PRIO_DEFAULT;
    p->time_slice = 10;
    p->queue_level = 0;
    
    return p;
}
```

### 3.2 Fork系统调用

**实现原理：**
1. 分配新进程结构
2. 复制父进程的页表（copy-on-write可选）
3. 复制trapframe
4. 设置返回值：子进程返回0，父进程返回子PID
5. 建立父子关系
6. 将子进程加入就绪队列

**关键代码：**
```c
int fork_process(void) {
    struct proc *np;
    struct proc *p = myproc();
    
    // 1. 分配进程结构
    np = alloc_proc();
    if(np == 0) return -1;
    
    // 2. 复制页表
    if(p->pagetable) {
        np->pagetable = copy_pagetable(p->pagetable, p->sz);
        np->sz = p->sz;
    }
    
    // 3. 复制trapframe
    *np->trapframe = *p->trapframe;
    np->trapframe->a0 = 0;  // 子进程返回0
    
    // 4. 设置父子关系
    np->parent = p;
    np->sibling_next = p->child_first;
    p->child_first = np;
    
    // 5. 设置为可运行
    np->state = RUNNABLE;
    
    return np->pid;  // 父进程返回子PID
}
```

### 3.3 上下文切换(swtch)

**汇编实现：**
```asm
swtch:
    # 保存当前上下文
    sd ra, 0(a0)
    sd sp, 8(a0)
    sd s0, 16(a0)
    ...
    sd s11, 104(a0)
    
    # 恢复新上下文
    ld ra, 0(a1)
    ld sp, 8(a1)
    ld s0, 16(a1)
    ...
    ld s11, 104(a1)
    
    ret  # 返回到新进程
```

**调用链：**
```
进程A → yield() → sched() → swtch() → scheduler() → swtch() → 进程B
```

### 3.4 多级反馈队列调度(MLFQ)

**算法原理：**
1. 维护4个优先级队列(Q0-Q3)
2. 新进程进入Q0（最高优先级）
3. 每个队列有不同的时间片：10, 20, 40, 80
4. 进程用完时间片后降到下一级队列
5. 始终从最高优先级队列选择进程

**实现要点：**
```c
struct mlfq {
    struct proc *queues[NQUEUE][NPROC];
    int head[NQUEUE];
    int tail[NQUEUE];
    int count[NQUEUE];
    uint64 time_slices[NQUEUE];
};

struct proc* mlfq_dequeue(void) {
    // 从高优先级队列开始查找
    for(int level = 0; level < NQUEUE; level++) {
        if(mlfq_queues.count[level] > 0) {
            p = mlfq_queues.queues[level][head[level]];
            // 设置时间片
            p->time_slice = mlfq_queues.time_slices[level];
            return p;
        }
    }
    return 0;
}
```

**优点：**
- 自适应：CPU密集型进程自动降级
- 响应快：I/O密集型进程保持高优先级
- 公平性：长时间运行的进程最终获得时间片

### 3.5 信号量(Semaphore)

**实现原理：**
```c
struct semaphore {
    struct spinlock lock;
    int value;
    int waiting_count;
};

void sem_wait(struct semaphore *sem) {
    acquire(&sem->lock);
    while(sem->value <= 0) {
        sleep(sem, &sem->lock);  // 释放锁并睡眠
    }
    sem->value--;
    release(&sem->lock);
}

void sem_signal(struct semaphore *sem) {
    acquire(&sem->lock);
    sem->value++;
    wakeup(sem);  // 唤醒等待进程
    release(&sem->lock);
}
```

**应用场景：**
- **互斥锁**：初始值=1
- **同步**：初始值=0
- **资源计数**：初始值=资源数量

### 3.6 条件变量(Condition Variable)

**实现原理：**
```c
void cond_wait(struct condvar *cv, struct spinlock *lk) {
    acquire(&cv->lock);
    release(lk);  // 释放外部锁
    sleep(cv, &cv->lock);
    release(&cv->lock);
    acquire(lk);  // 重新获取外部锁
}

void cond_signal(struct condvar *cv) {
    acquire(&cv->lock);
    wakeup(cv);
    release(&cv->lock);
}
```

**使用模式：**
```c
// 等待者
acquire(&lock);
while(!condition) {
    cond_wait(&cv, &lock);
}
// 条件满足，执行操作
release(&lock);

// 信号者
acquire(&lock);
condition = true;
cond_signal(&cv);
release(&lock);
```

### 3.7 读写锁(Read-Write Lock)

**实现原理：**
- 多个读者可以同时持有锁
- 写者独占锁
- 优先级：写者优先（避免写者饥饿）

```c
void rwlock_read_lock(struct rwlock *rw) {
    acquire(&rw->lock);
    // 等待写者完成且没有等待的写者
    while(rw->writers > 0 || rw->write_waiting > 0) {
        sleep(rw, &rw->lock);
    }
    rw->readers++;
    release(&rw->lock);
}

void rwlock_write_lock(struct rwlock *rw) {
    acquire(&rw->lock);
    rw->write_waiting++;
    // 等待所有读者和写者完成
    while(rw->readers > 0 || rw->writers > 0) {
        sleep(rw, &rw->lock);
    }
    rw->write_waiting--;
    rw->writers = 1;
    release(&rw->lock);
}
```

## 四、关键问题与解答

### Q1: 为什么需要ZOMBIE状态？

**答：** ZOMBIE状态用于保存进程的退出状态，直到父进程调用wait()回收。

**原因：**
1. 父进程需要知道子进程的退出状态
2. 子进程不能立即释放资源，否则父进程无法获取退出状态
3. 避免"孤儿进程"问题

### Q2: 如何防止lost wakeup问题？

**答：** sleep()和wakeup()的正确使用顺序：

```c
// 正确的方式
acquire(&lock);
while(!condition) {
    sleep(chan, &lock);  // 原子地释放锁并睡眠
}
release(&lock);

// 错误的方式（会导致lost wakeup）
if(!condition) {
    sleep(chan, 0);  // 在检查条件和睡眠之间可能被唤醒
}
```

### Q3: fork()的性能瓶颈在哪里？

**答：** 主要瓶颈是内存复制。

**优化方案：**
1. **写时复制(COW)**：共享页表，只在写入时复制
2. **虚拟内存**：只复制页表，不复制物理页
3. **延迟复制**：按需复制

### Q4: 如何实现公平调度？

**答：** 不同调度算法的公平性：

- **轮转调度**：时间片相等，绝对公平
- **优先级调度**：按优先级分配，可能导致饥饿
- **MLFQ**：动态调整优先级，兼顾响应和公平
- **CFS**：虚拟运行时间最小的进程优先，加权公平

### Q5: 为什么上下文切换开销大？

**答：** 上下文切换的开销来源：

1. **寄存器保存/恢复**：约100个CPU周期
2. **TLB刷新**：切换页表导致TLB失效
3. **缓存污染**：新进程的数据不在缓存中
4. **间接开销**：调度器决策、队列管理

**优化方法：**
- 减少不必要的切换
- 使用ASID避免TLB刷新
- CPU亲和性保持缓存热度

## 五、测试用例

### 5.1 进程创建测试

```c
void test_process_creation(void) {
    int pid1 = create_process(simple_task, "task1");
    int pid2 = create_process(simple_task, "task2");
    int pid3 = create_process(simple_task, "task3");
    
    // 观察进程表
    debug_proc_table();
}
```

### 5.2 Fork测试

```c
void test_fork_basic(void) {
    int pid = fork_process();
    
    if(pid == 0) {
        // 子进程
        printf("I am child, my PID is %d\n", myproc()->pid);
        exit_process(42);
    } else {
        // 父进程
        printf("I am parent, child PID is %d\n", pid);
        int status;
        wait_process(&status);
        printf("Child exited with status %d\n", status);
    }
}
```

### 5.3 调度算法测试

```c
void test_mlfq_sched(void) {
    set_sched_policy(SCHED_MLFQ);
    
    // 创建CPU密集型进程
    for(int i = 0; i < 4; i++) {
        create_process(cpu_intensive_task, "cpu_task");
    }
    
    // 观察MLFQ行为
    sched_stats();
}
```

### 5.4 生产者-消费者测试

```c
void test_producer_consumer(void) {
    sem_init(&empty, BUFFER_SIZE, "empty");
    sem_init(&full, 0, "full");
    sem_init(&mutex, 1, "mutex");
    
    create_process(producer, "producer1");
    create_process(producer, "producer2");
    create_process(consumer, "consumer1");
    create_process(consumer, "consumer2");
}
```

## 六、编译与运行

### 6.1 项目结构

```
kernel/
├── proc/
│   ├── proc.c          # 进程管理
│   ├── sched.c         # 调度算法
│   ├── sched.h
│   └── swtch.S         # 上下文切换
├── sync/
│   ├── sem.c           # 同步原语
│   ├── sem.h
│   └── spinlock.c
├── mm/
│   └── vm.c            # 页表复制(copy_pagetable)
└── test/
    ├── test_proc.c               # 基本测试
    ├── test_proc_advanced.c      # 高级测试
    └── test_proc_advanced.h
```

### 6.2 编译

```bash
cd kernel
make clean
make
```

### 6.3 运行测试

在主函数中调用：
```c
#include "test/test_proc_advanced.h"

void main() {
    // 初始化
    pmm_init();
    kvminit();
    proc_init();
    sched_init();
    
    // 运行测试
    test_process_advanced();
    
    // 启动调度器
    scheduler();
}
```

## 七、性能分析

### 7.1 调度器性能对比

| 调度算法 | 响应时间 | 吞吐量 | 公平性 | 复杂度 |
|---------|---------|-------|-------|-------|
| 轮转(RR) | 中等 | 高 | 高 | O(1) |
| 优先级 | 低 | 高 | 低 | O(n) |
| MLFQ | 低 | 中 | 中 | O(n) |
| CFS | 中等 | 中 | 高 | O(log n) |

### 7.2 上下文切换开销

- **直接开销**: 200-300个CPU周期
- **间接开销**: 2000-3000个CPU周期（缓存、TLB）
- **总开销**: 约1-2微秒（现代CPU）

### 7.3 优化建议

1. **减少切换频率**：增大时间片
2. **CPU亲和性**：进程绑定到特定CPU
3. **批处理调度**：减少调度器运行次数
4. **用户级线程**：避免内核态切换

## 八、扩展实验

### 8.1 实现写时复制(COW)

在fork时不立即复制物理页：
```c
int fork_process(void) {
    // 标记所有页为只读
    // 在缺页异常时才复制
}
```

### 8.2 实现多核调度

为每个CPU维护运行队列：
```c
struct cpu {
    struct proc *runqueue[NPROC];
    int runqueue_count;
};
```

### 8.3 实现负载均衡

定期迁移进程到空闲CPU：
```c
void load_balance(void) {
    // 计算每个CPU的负载
    // 从繁忙CPU迁移进程到空闲CPU
}
```

## 九、实验总结

通过本实验，你应该掌握：

1. ✅ **进程抽象**：理解进程结构体的设计
2. ✅ **进程创建**：掌握allocproc和fork的实现
3. ✅ **上下文切换**：理解寄存器保存和栈切换
4. ✅ **调度算法**：实现多种调度策略
5. ✅ **同步原语**：掌握信号量、条件变量、读写锁
6. ✅ **资源管理**：理解进程资源的分配和回收

**关键收获：**
- 操作系统如何抽象进程
- 调度算法如何影响系统性能
- 同步原语如何避免竞态条件
- 上下文切换的真实开销

## 十、参考资料

1. **《xv6手册》** - MIT 6.S081课程
2. **《操作系统概念》** - Silberschatz等著，进程管理章节
3. **RISC-V调用约定** - https://riscv.org/specifications/
4. **Linux CFS调度器** - kernel/sched/fair.c
5. **《深入理解计算机系统》** - 异常控制流章节

## 附录：完整代码清单

详细代码请参考：
- `kernel/proc/proc.c` - 进程管理核心
- `kernel/proc/sched.c` - 调度算法
- `kernel/sync/sem.c` - 同步原语
- `kernel/test/test_proc_advanced.c` - 测试用例

---

**实验完成标志：**
- [ ] 所有测试用例通过
- [ ] 无内存泄漏
- [ ] 无死锁情况
- [ ] 调度统计正常
- [ ] 文档完整清晰
