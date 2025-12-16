#ifndef _SEM_H_
#define _SEM_H_

#include "types.h"
#include "sync/spinlock.h"

// ==================== 信号量 ====================

struct semaphore {
    struct spinlock lock;    // 保护信号量的锁
    int value;               // 信号量值
    char name[16];           // 信号量名称
    int waiting_count;       // 等待进程数（用于统计）
};

// 信号量操作
void sem_init(struct semaphore *sem, int value, char *name);
void sem_wait(struct semaphore *sem);     // P操作（等待）
void sem_signal(struct semaphore *sem);   // V操作（信号）
int sem_trywait(struct semaphore *sem);   // 非阻塞P操作
int sem_getvalue(struct semaphore *sem);  // 获取当前值

// ==================== 条件变量 ====================

struct condvar {
    struct spinlock lock;    // 保护条件变量的锁
    char name[16];           // 条件变量名称
    int waiting_count;       // 等待进程数
};

// 条件变量操作
void cond_init(struct condvar *cv, char *name);
void cond_wait(struct condvar *cv, struct spinlock *lk);    // 等待条件
void cond_signal(struct condvar *cv);                        // 唤醒一个等待进程
void cond_broadcast(struct condvar *cv);                     // 唤醒所有等待进程

// ==================== 读写锁 ====================

struct rwlock {
    struct spinlock lock;    // 保护读写锁的锁
    int readers;             // 当前读者数
    int writers;             // 当前写者数（0或1）
    int write_waiting;       // 等待写的进程数
    char name[16];           // 读写锁名称
};

// 读写锁操作
void rwlock_init(struct rwlock *rw, char *name);
void rwlock_read_lock(struct rwlock *rw);     // 获取读锁
void rwlock_read_unlock(struct rwlock *rw);   // 释放读锁
void rwlock_write_lock(struct rwlock *rw);    // 获取写锁
void rwlock_write_unlock(struct rwlock *rw);  // 释放写锁

#endif // _SEM_H_
