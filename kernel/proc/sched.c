#include "proc/sched.h"
#include "proc.h"
#include "defs.h"
#include "lib/printf.h"
#include "arch/riscv/riscv.h"
#include "sync/spinlock.h"

// 全局调度器状态
enum sched_policy current_policy = SCHED_RR;  // 默认轮转调度
struct mlfq mlfq_queues;
static struct spinlock sched_lock;

// ==================== 调度器初始化 ====================

void sched_init(void) {
    initlock(&sched_lock, "scheduler");
    mlfq_init();
    current_policy = SCHED_MLFQ;  // 默认使用多级反馈队列
}

// ==================== 多级反馈队列调度器 ====================

// 初始化MLFQ
void mlfq_init(void) {
    for(int i = 0; i < NQUEUE; i++) {
        mlfq_queues.head[i] = 0;
        mlfq_queues.tail[i] = 0;
        mlfq_queues.count[i] = 0;
        // 时间片随队列级别递增：10, 20, 40, 80
        mlfq_queues.time_slices[i] = BASE_TIME_SLICE * (1 << i);
        
        for(int j = 0; j < NPROC; j++) {
            mlfq_queues.queues[i][j] = 0;
        }
    }
}

// 将进程加入MLFQ
void mlfq_enqueue(struct proc *p) {
    if(p == 0 || p->state != RUNNABLE)
        return;
    
    int level = p->queue_level;
    if(level < 0) level = 0;
    if(level >= NQUEUE) level = NQUEUE - 1;
    
    acquire(&sched_lock);
    
    // 检查是否已在队列中
    for(int i = 0; i < mlfq_queues.count[level]; i++) {
        int idx = (mlfq_queues.head[level] + i) % NPROC;
        if(mlfq_queues.queues[level][idx] == p) {
            release(&sched_lock);
            return;  // 已在队列中
        }
    }
    
    // 加入队列尾部
    if(mlfq_queues.count[level] < NPROC) {
        mlfq_queues.queues[level][mlfq_queues.tail[level]] = p;
        mlfq_queues.tail[level] = (mlfq_queues.tail[level] + 1) % NPROC;
        mlfq_queues.count[level]++;
    }
    
    release(&sched_lock);
}

// 从MLFQ取出下一个进程
struct proc* mlfq_dequeue(void) {
    struct proc *p = 0;
    
    acquire(&sched_lock);
    
    // 从高优先级队列开始查找
    for(int level = 0; level < NQUEUE; level++) {
        if(mlfq_queues.count[level] > 0) {
            p = mlfq_queues.queues[level][mlfq_queues.head[level]];
            mlfq_queues.queues[level][mlfq_queues.head[level]] = 0;
            mlfq_queues.head[level] = (mlfq_queues.head[level] + 1) % NPROC;
            mlfq_queues.count[level]--;
            
            if(p) {
                // 设置时间片
                p->time_slice = mlfq_queues.time_slices[level];
                p->time_used = 0;
            }
            break;
        }
    }
    
    release(&sched_lock);
    return p;
}

// 更新进程队列级别
void mlfq_update(struct proc *p) {
    if(p == 0)
        return;
    
    // 如果进程用完时间片，降低优先级
    if(p->time_used >= p->time_slice) {
        if(p->queue_level < NQUEUE - 1) {
            p->queue_level++;
        }
        p->time_used = 0;
    }
}

// MLFQ调度器主循环
void mlfq_scheduler(void) {
    struct cpu *c = mycpu();
    c->proc = 0;
    
    for(;;) {
        intr_on();
        
        // 尝试从MLFQ获取进程
        struct proc *p = mlfq_dequeue();
        
        if(p) {
            acquire(&p->lock);
            if(p->state == RUNNABLE) {
                p->state = RUNNING;
                c->proc = p;
                p->last_run_time = r_time();
                
                swtch(&c->context, &p->context);
                
                // 进程让出CPU后，更新统计信息
                uint64 run_time = r_time() - p->last_run_time;
                p->run_time += run_time;
                p->time_used += run_time;
                
                // 更新队列级别
                mlfq_update(p);
                
                // 如果进程仍然可运行，重新加入队列
                if(p->state == RUNNABLE) {
                    mlfq_enqueue(p);
                }
                
                c->proc = 0;
            }
            release(&p->lock);
        } else {
            // 没有进程可运行，扫描进程表
            for(p = proc; p < &proc[NPROC]; p++) {
                acquire(&p->lock);
                if(p->state == RUNNABLE) {
                    mlfq_enqueue(p);
                }
                release(&p->lock);
            }
        }
    }
}

// ==================== 优先级调度器 ====================

// 选择优先级最高的进程
struct proc* priority_pick_next(void) {
    struct proc *p;
    struct proc *best = 0;
    int best_priority = -1;
    
    for(p = proc; p < &proc[NPROC]; p++) {
        acquire(&p->lock);
        if(p->state == RUNNABLE) {
            if(p->priority > best_priority) {
                best = p;
                best_priority = p->priority;
            }
        }
        release(&p->lock);
    }
    
    return best;
}

// 优先级调度器
void priority_scheduler(void) {
    struct cpu *c = mycpu();
    c->proc = 0;
    
    for(;;) {
        intr_on();
        
        struct proc *p = priority_pick_next();
        if(p) {
            acquire(&p->lock);
            if(p->state == RUNNABLE) {
                p->state = RUNNING;
                c->proc = p;
                p->last_run_time = r_time();
                
                swtch(&c->context, &p->context);
                
                uint64 run_time = r_time() - p->last_run_time;
                p->run_time += run_time;
                
                c->proc = 0;
            }
            release(&p->lock);
        }
    }
}

// ==================== CFS调度器(简化版) ====================

// 选择虚拟运行时间最小的进程
struct proc* cfs_pick_next(void) {
    struct proc *p;
    struct proc *best = 0;
    uint64 min_vruntime = (uint64)-1;
    
    for(p = proc; p < &proc[NPROC]; p++) {
        acquire(&p->lock);
        if(p->state == RUNNABLE) {
            // 虚拟运行时间 = 实际运行时间 / (优先级+1)
            uint64 vruntime = p->run_time / (p->priority + 1);
            if(vruntime < min_vruntime) {
                best = p;
                min_vruntime = vruntime;
            }
        }
        release(&p->lock);
    }
    
    return best;
}

// CFS调度器
void cfs_scheduler(void) {
    struct cpu *c = mycpu();
    c->proc = 0;
    
    for(;;) {
        intr_on();
        
        struct proc *p = cfs_pick_next();
        if(p) {
            acquire(&p->lock);
            if(p->state == RUNNABLE) {
                p->state = RUNNING;
                c->proc = p;
                p->last_run_time = r_time();
                
                swtch(&c->context, &p->context);
                
                uint64 run_time = r_time() - p->last_run_time;
                p->run_time += run_time;
                
                c->proc = 0;
            }
            release(&p->lock);
        }
    }
}

// ==================== 调度策略管理 ====================

void set_sched_policy(enum sched_policy policy) {
    acquire(&sched_lock);
    current_policy = policy;
    release(&sched_lock);
}

enum sched_policy get_sched_policy(void) {
    enum sched_policy policy;
    acquire(&sched_lock);
    policy = current_policy;
    release(&sched_lock);
    return policy;
}

// ==================== 调度统计 ====================

void sched_stats(void) {
    static const char *policy_names[] = {
        [SCHED_RR] = "Round Robin",
        [SCHED_PRIORITY] = "Priority",
        [SCHED_MLFQ] = "Multi-Level Feedback Queue",
        [SCHED_CFS] = "CFS (Simplified)"
    };
    
    printf("\n=== Scheduler Statistics ===\n");
    printf("Current Policy: %s\n", policy_names[current_policy]);
    
    if(current_policy == SCHED_MLFQ) {
        printf("\nMLFQ Queue Status:\n");
        for(int i = 0; i < NQUEUE; i++) {
            printf("  Queue %d: %d processes, time_slice=%lu\n", 
                   i, mlfq_queues.count[i], mlfq_queues.time_slices[i]);
        }
    }
    
    printf("\nProcess Statistics:\n");
    printf("PID\tPriority\tQueue\tRun Time\tSwitches\n");
    printf("---\t--------\t-----\t--------\t--------\n");
    
    for(struct proc *p = proc; p < &proc[NPROC]; p++) {
        if(p->state != UNUSED) {
            printf("%d\t%d\t\t%d\t%lu\t\t%lu\n",
                   p->pid, p->priority, p->queue_level,
                   p->run_time, p->switches);
        }
    }
    printf("\n");
}
