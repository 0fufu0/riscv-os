#ifndef _TEST_PROC_ADVANCED_H_
#define _TEST_PROC_ADVANCED_H_

// 高级进程管理测试函数

// fork测试
void test_fork_basic(void);           // 基本fork测试
void test_fork_chain(void);           // fork链测试
void test_fork_tree(void);            // fork树测试

// 调度算法测试
void test_round_robin(void);          // 轮转调度测试
void test_priority_sched(void);       // 优先级调度测试
void test_mlfq_sched(void);           // 多级反馈队列测试
void test_cfs_sched(void);            // CFS调度测试

// 同步原语测试
void test_semaphore(void);            // 信号量测试
void test_producer_consumer(void);    // 生产者消费者（信号量版）
void test_condvar(void);              // 条件变量测试
void test_rwlock(void);               // 读写锁测试

// 综合测试
void test_process_advanced(void);     // 高级进程管理综合测试

#endif // _TEST_PROC_ADVANCED_H_
