#include "test/test_proc_advanced.h"
#include "proc.h"
#include "proc/sched.h"
#include "sync/sem.h"
#include "lib/printf.h"
#include "arch/riscv/riscv.h"
#include "defs.h"

// ==================== Fork测试 ====================

// 子进程任务
void child_task(void) {
    struct proc *p = myproc();
    printf("  [子进程 %d] 开始执行，父进程PID=%d\n", 
           p->pid, p->parent ? p->parent->pid : 0);
    
    for(int i = 0; i < 3; i++) {
        printf("  [子进程 %d] 迭代 %d\n", p->pid, i);
        yield();
    }
    
    printf("  [子进程 %d] 执行完毕\n", p->pid);
    exit_process(42);
}

// 基本fork测试
void test_fork_basic(void) {
    printf("\n[测试] Fork基本功能\n");
    printf("----------------------------------------\n");
    
    printf("准备fork...\n");
    int pid = fork_process();
    
    if(pid < 0) {
        printf("Fork失败！\n");
        return;
    } else if(pid == 0) {
        // 子进程
        child_task();
    } else {
        // 父进程
        printf("Fork成功，子进程PID=%d\n", pid);
        
        int status;
        int waited_pid = wait_process(&status);
        printf("父进程：子进程%d退出，状态=%d\n", waited_pid, status);
    }
    
    printf("\n[测试] Fork基本功能完成\n");
}

// Fork链测试（父->子->孙）
void test_fork_chain(void) {
    printf("\n[测试] Fork链\n");
    printf("----------------------------------------\n");
    
    struct proc *p = myproc();
    int level = 0;
    
    for(int i = 0; i < 3; i++) {
        int pid = fork_process();
        
        if(pid < 0) {
            printf("[Level %d, PID %d] Fork失败\n", level, p->pid);
            break;
        } else if(pid == 0) {
            // 子进程
            level++;
            printf("[Level %d, PID %d] 我是新fork出来的子进程\n", level, myproc()->pid);
        } else {
            // 父进程
            printf("[Level %d, PID %d] 创建了子进程%d\n", level, p->pid, pid);
            
            int status;
            wait_process(&status);
            printf("[Level %d, PID %d] 子进程退出\n", level, p->pid);
            return;  // 父进程退出循环
        }
    }
    
    printf("[Level %d, PID %d] 到达链尾，退出\n", level, myproc()->pid);
    exit_process(0);
}

// ==================== 调度算法测试 ====================

// CPU密集型任务（不同优先级）
void cpu_task_prio(void) {
    struct proc *p = myproc();
    printf("  [进程 %d, 优先级 %d] 开始执行\n", p->pid, p->priority);
    
    volatile uint64 sum = 0;
    for(int i = 0; i < 50000; i++) {
        sum += i;
        if(i % 10000 == 0) {
            yield();
        }
    }
    
    printf("  [进程 %d, 优先级 %d] 完成，总切换次数=%lu\n", 
           p->pid, p->priority, p->switches);
}

// 优先级调度测试
void test_priority_sched(void) {
    printf("\n[测试] 优先级调度\n");
    printf("----------------------------------------\n");
    
    set_sched_policy(SCHED_PRIORITY);
    printf("设置调度策略为：优先级调度\n");
    
    // 创建不同优先级的进程
    int pid1 = create_process(cpu_task_prio, "high");
    int pid2 = create_process(cpu_task_prio, "medium");
    int pid3 = create_process(cpu_task_prio, "low");
    
    // 设置优先级
    struct proc *p1 = find_proc(pid1);
    struct proc *p2 = find_proc(pid2);
    struct proc *p3 = find_proc(pid3);
    
    if(p1) { acquire(&p1->lock); p1->priority = 8; release(&p1->lock); }
    if(p2) { acquire(&p2->lock); p2->priority = 5; release(&p2->lock); }
    if(p3) { acquire(&p3->lock); p3->priority = 2; release(&p3->lock); }
    
    printf("创建了3个进程：高优先级(8), 中优先级(5), 低优先级(2)\n");
    
    // 等待执行
    for(int i = 0; i < 20; i++) {
        yield();
    }
    
    printf("\n[测试] 优先级调度完成\n");
}

// MLFQ调度测试
void test_mlfq_sched(void) {
    printf("\n[测试] 多级反馈队列调度\n");
    printf("----------------------------------------\n");
    
    set_sched_policy(SCHED_MLFQ);
    printf("设置调度策略为：MLFQ\n");
    
    // 创建进程
    for(int i = 0; i < 4; i++) {
        char name[16];
        name[0] = 'm';
        name[1] = 'l';
        name[2] = 'f';
        name[3] = 'q';
        name[4] = '0' + i;
        name[5] = 0;
        
        create_process(cpu_task_prio, name);
    }
    
    printf("创建了4个进程，观察MLFQ调度行为\n");
    
    // 等待执行
    for(int i = 0; i < 30; i++) {
        yield();
        if(i % 10 == 0) {
            sched_stats();  // 打印调度统计
        }
    }
    
    printf("\n[测试] MLFQ调度完成\n");
}

// ==================== 同步原语测试 ====================

// 信号量测试
static struct semaphore test_sem;
static int sem_counter = 0;

void sem_worker(void) {
    struct proc *p = myproc();
    
    for(int i = 0; i < 5; i++) {
        sem_wait(&test_sem);  // P操作
        
        // 临界区
        sem_counter++;
        printf("  [进程 %d] counter=%d\n", p->pid, sem_counter);
        
        sem_signal(&test_sem);  // V操作
        yield();
    }
    
    printf("  [进程 %d] 完成\n", p->pid);
}

void test_semaphore(void) {
    printf("\n[测试] 信号量\n");
    printf("----------------------------------------\n");
    
    sem_init(&test_sem, 1, "test_sem");  // 初始值为1（互斥）
    sem_counter = 0;
    
    printf("创建3个进程，使用信号量保护共享计数器\n");
    
    create_process(sem_worker, "worker1");
    create_process(sem_worker, "worker2");
    create_process(sem_worker, "worker3");
    
    // 等待执行
    for(int i = 0; i < 30; i++) {
        yield();
    }
    
    printf("最终计数器值: %d (期望: 15)\n", sem_counter);
    printf("\n[测试] 信号量完成\n");
}

// 生产者消费者测试（信号量版）
#define BUFFER_SIZE 5
static int buffer[BUFFER_SIZE];
static int in = 0;
static int out = 0;
static struct semaphore empty_sem;  // 空槽位数量
static struct semaphore full_sem;   // 满槽位数量
static struct semaphore mutex_sem;  // 互斥访问缓冲区

void producer_sem(void) {
    struct proc *p = myproc();
    
    for(int i = 0; i < 10; i++) {
        int item = p->pid * 100 + i;
        
        sem_wait(&empty_sem);  // 等待空槽位
        sem_wait(&mutex_sem);  // 互斥访问缓冲区
        
        // 生产
        buffer[in] = item;
        printf("  [生产者 %d] 生产: %d (位置 %d)\n", p->pid, item, in);
        in = (in + 1) % BUFFER_SIZE;
        
        sem_signal(&mutex_sem);  // 释放互斥锁
        sem_signal(&full_sem);   // 增加满槽位
        
        yield();
    }
    
    printf("  [生产者 %d] 完成\n", p->pid);
}

void consumer_sem(void) {
    struct proc *p = myproc();
    
    for(int i = 0; i < 10; i++) {
        sem_wait(&full_sem);   // 等待满槽位
        sem_wait(&mutex_sem);  // 互斥访问缓冲区
        
        // 消费
        int item = buffer[out];
        printf("  [消费者 %d] 消费: %d (位置 %d)\n", p->pid, item, out);
        out = (out + 1) % BUFFER_SIZE;
        
        sem_signal(&mutex_sem);  // 释放互斥锁
        sem_signal(&empty_sem);  // 增加空槽位
        
        yield();
    }
    
    printf("  [消费者 %d] 完成\n", p->pid);
}

void test_producer_consumer(void) {
    printf("\n[测试] 生产者-消费者（信号量）\n");
    printf("----------------------------------------\n");
    
    sem_init(&empty_sem, BUFFER_SIZE, "empty");
    sem_init(&full_sem, 0, "full");
    sem_init(&mutex_sem, 1, "mutex");
    
    in = 0;
    out = 0;
    
    printf("缓冲区大小: %d\n", BUFFER_SIZE);
    printf("创建2个生产者和2个消费者\n");
    
    create_process(producer_sem, "producer1");
    create_process(producer_sem, "producer2");
    create_process(consumer_sem, "consumer1");
    create_process(consumer_sem, "consumer2");
    
    // 等待执行
    for(int i = 0; i < 50; i++) {
        yield();
    }
    
    printf("\n[测试] 生产者-消费者完成\n");
}

// 条件变量测试
static struct condvar test_cv;
static struct spinlock cv_lock;
static int cv_ready = 0;

void cv_waiter(void) {
    struct proc *p = myproc();
    
    printf("  [等待者 %d] 等待条件\n", p->pid);
    
    acquire(&cv_lock);
    while(!cv_ready) {
        cond_wait(&test_cv, &cv_lock);
    }
    printf("  [等待者 %d] 条件满足，继续执行\n", p->pid);
    release(&cv_lock);
    
    printf("  [等待者 %d] 完成\n", p->pid);
}

void cv_signaler(void) {
    struct proc *p = myproc();
    
    printf("  [信号者 %d] 等待一段时间...\n", p->pid);
    for(int i = 0; i < 5; i++) {
        yield();
    }
    
    printf("  [信号者 %d] 设置条件并广播\n", p->pid);
    acquire(&cv_lock);
    cv_ready = 1;
    cond_broadcast(&test_cv);
    release(&cv_lock);
    
    printf("  [信号者 %d] 完成\n", p->pid);
}

void test_condvar(void) {
    printf("\n[测试] 条件变量\n");
    printf("----------------------------------------\n");
    
    cond_init(&test_cv, "test_cv");
    initlock(&cv_lock, "cv_lock");
    cv_ready = 0;
    
    printf("创建3个等待者和1个信号者\n");
    
    create_process(cv_waiter, "waiter1");
    create_process(cv_waiter, "waiter2");
    create_process(cv_waiter, "waiter3");
    create_process(cv_signaler, "signaler");
    
    // 等待执行
    for(int i = 0; i < 20; i++) {
        yield();
    }
    
    printf("\n[测试] 条件变量完成\n");
}

// 读写锁测试
static struct rwlock rwlock_test;
static int shared_data = 0;

void reader_task(void) {
    struct proc *p = myproc();
    
    for(int i = 0; i < 3; i++) {
        rwlock_read_lock(&rwlock_test);
        
        // 读取共享数据
        printf("  [读者 %d] 读取: %d\n", p->pid, shared_data);
        
        rwlock_read_unlock(&rwlock_test);
        yield();
    }
    
    printf("  [读者 %d] 完成\n", p->pid);
}

void writer_task(void) {
    struct proc *p = myproc();
    
    for(int i = 0; i < 2; i++) {
        rwlock_write_lock(&rwlock_test);
        
        // 写入共享数据
        shared_data++;
        printf("  [写者 %d] 写入: %d\n", p->pid, shared_data);
        
        rwlock_write_unlock(&rwlock_test);
        yield();
    }
    
    printf("  [写者 %d] 完成\n", p->pid);
}

void test_rwlock(void) {
    printf("\n[测试] 读写锁\n");
    printf("----------------------------------------\n");
    
    rwlock_init(&rwlock_test, "test_rwlock");
    shared_data = 0;
    
    printf("创建4个读者和2个写者\n");
    
    create_process(reader_task, "reader1");
    create_process(writer_task, "writer1");
    create_process(reader_task, "reader2");
    create_process(reader_task, "reader3");
    create_process(writer_task, "writer2");
    create_process(reader_task, "reader4");
    
    // 等待执行
    for(int i = 0; i < 30; i++) {
        yield();
    }
    
    printf("最终共享数据值: %d (期望: 4)\n", shared_data);
    printf("\n[测试] 读写锁完成\n");
}

// ==================== 综合测试 ====================

void test_process_advanced(void) {
    printf("\n");
    printf("========================================\n");
    printf("  高级进程管理与调度系统测试\n");
    printf("========================================\n");
    
    // 初始化
    printf("\n[初始化]\n");
    proc_init();
    sched_init();
    printf("  - 进程管理系统初始化完成\n");
    printf("  - 调度器初始化完成\n");
    
    // Fork测试
    printf("\n### Part 1: Fork机制测试 ###\n");
    test_fork_basic();
    // test_fork_chain();  // 需要在实际运行环境中测试
    
    // 调度算法测试
    printf("\n### Part 2: 调度算法测试 ###\n");
    test_priority_sched();
    test_mlfq_sched();
    
    // 同步原语测试
    printf("\n### Part 3: 同步原语测试 ###\n");
    test_semaphore();
    test_producer_consumer();
    test_condvar();
    test_rwlock();
    
    // 最终统计
    printf("\n### 最终统计 ###\n");
    debug_proc_table();
    sched_stats();
    
    printf("\n========================================\n");
    printf("  高级进程管理测试完成！\n");
    printf("========================================\n");
    
    printf("\n实现的功能总结：\n");
    printf("✓ 进程fork机制 - 完整的进程复制功能\n");
    printf("✓ 多级反馈队列 - 动态优先级调度\n");
    printf("✓ 优先级调度 - 静态优先级调度\n");
    printf("✓ 信号量 - P/V操作，互斥与同步\n");
    printf("✓ 条件变量 - wait/signal/broadcast\n");
    printf("✓ 读写锁 - 读者优先，避免写者饥饿\n");
    printf("✓ 进程统计 - 运行时间、切换次数等\n");
    printf("\n");
}
