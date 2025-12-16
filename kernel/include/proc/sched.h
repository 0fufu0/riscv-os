#ifndef _SCHED_H_
#define _SCHED_H_

#include "proc.h"

// 多级反馈队列参数
#define NQUEUE 4              // 队列数量
#define BASE_TIME_SLICE 10    // 基础时间片

// 调度策略枚举
enum sched_policy {
    SCHED_RR,      // 轮转调度
    SCHED_PRIORITY,// 优先级调度
    SCHED_MLFQ,    // 多级反馈队列
    SCHED_CFS      // 完全公平调度器(简化版)
};

// 多级反馈队列结构
struct mlfq {
    struct proc *queues[NQUEUE][NPROC];  // 每个优先级队列
    int head[NQUEUE];                     // 队列头
    int tail[NQUEUE];                     // 队列尾
    int count[NQUEUE];                    // 队列中进程数
    uint64 time_slices[NQUEUE];          // 各队列时间片
};

// 全局调度器状态
extern enum sched_policy current_policy;
extern struct mlfq mlfq_queues;

// 调度器初始化
void sched_init(void);

// 多级反馈队列调度器
void mlfq_init(void);
void mlfq_enqueue(struct proc *p);
struct proc* mlfq_dequeue(void);
void mlfq_update(struct proc *p);
void mlfq_scheduler(void) __attribute__((noreturn));

// 优先级调度器
struct proc* priority_pick_next(void);
void priority_scheduler(void) __attribute__((noreturn));

// CFS调度器(简化版)
struct proc* cfs_pick_next(void);
void cfs_scheduler(void) __attribute__((noreturn));

// 设置调度策略
void set_sched_policy(enum sched_policy policy);
enum sched_policy get_sched_policy(void);

// 调度统计
void sched_stats(void);

#endif // _SCHED_H_
