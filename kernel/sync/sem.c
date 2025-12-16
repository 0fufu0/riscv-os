#include "sync/sem.h"
#include "proc.h"
#include "defs.h"
#include "lib/printf.h"

// ==================== 信号量实现 ====================

// 初始化信号量
void sem_init(struct semaphore *sem, int value, char *name) {
    initlock(&sem->lock, "semaphore");
    sem->value = value;
    sem->waiting_count = 0;
    
    if(name) {
        int i;
        for(i = 0; i < sizeof(sem->name)-1 && name[i]; i++) {
            sem->name[i] = name[i];
        }
        sem->name[i] = 0;
    } else {
        sem->name[0] = 0;
    }
}

// P操作（等待/减少）
void sem_wait(struct semaphore *sem) {
    acquire(&sem->lock);
    
    while(sem->value <= 0) {
        // 信号量值为0，需要等待
        sem->waiting_count++;
        sleep(sem, &sem->lock);  // 释放锁并睡眠
        sem->waiting_count--;
    }
    
    // 减少信号量值
    sem->value--;
    
    release(&sem->lock);
}

// V操作（信号/增加）
void sem_signal(struct semaphore *sem) {
    acquire(&sem->lock);
    
    // 增加信号量值
    sem->value++;
    
    // 唤醒一个等待的进程
    wakeup(sem);
    
    release(&sem->lock);
}

// 非阻塞P操作
int sem_trywait(struct semaphore *sem) {
    int result = -1;
    
    acquire(&sem->lock);
    
    if(sem->value > 0) {
        sem->value--;
        result = 0;
    }
    
    release(&sem->lock);
    return result;
}

// 获取信号量当前值
int sem_getvalue(struct semaphore *sem) {
    int value;
    
    acquire(&sem->lock);
    value = sem->value;
    release(&sem->lock);
    
    return value;
}

// ==================== 条件变量实现 ====================

// 初始化条件变量
void cond_init(struct condvar *cv, char *name) {
    initlock(&cv->lock, "condvar");
    cv->waiting_count = 0;
    
    if(name) {
        int i;
        for(i = 0; i < sizeof(cv->name)-1 && name[i]; i++) {
            cv->name[i] = name[i];
        }
        cv->name[i] = 0;
    } else {
        cv->name[0] = 0;
    }
}

// 等待条件
// 调用前必须持有lk锁，该函数会释放lk并等待，被唤醒后重新获取lk
void cond_wait(struct condvar *cv, struct spinlock *lk) {
    if(lk == 0)
        panic("cond_wait: null lock");
    
    acquire(&cv->lock);
    cv->waiting_count++;
    release(lk);  // 释放外部锁
    
    // 在条件变量上睡眠
    sleep(cv, &cv->lock);
    
    cv->waiting_count--;
    release(&cv->lock);
    
    acquire(lk);  // 重新获取外部锁
}

// 唤醒一个等待的进程
void cond_signal(struct condvar *cv) {
    acquire(&cv->lock);
    
    if(cv->waiting_count > 0) {
        wakeup(cv);
    }
    
    release(&cv->lock);
}

// 唤醒所有等待的进程
void cond_broadcast(struct condvar *cv) {
    acquire(&cv->lock);
    
    if(cv->waiting_count > 0) {
        wakeup(cv);  // wakeup会唤醒所有等待该通道的进程
    }
    
    release(&cv->lock);
}

// ==================== 读写锁实现 ====================

// 初始化读写锁
void rwlock_init(struct rwlock *rw, char *name) {
    initlock(&rw->lock, "rwlock");
    rw->readers = 0;
    rw->writers = 0;
    rw->write_waiting = 0;
    
    if(name) {
        int i;
        for(i = 0; i < sizeof(rw->name)-1 && name[i]; i++) {
            rw->name[i] = name[i];
        }
        rw->name[i] = 0;
    } else {
        rw->name[0] = 0;
    }
}

// 获取读锁
void rwlock_read_lock(struct rwlock *rw) {
    acquire(&rw->lock);
    
    // 等待写者完成，且没有等待的写者（避免写者饥饿）
    while(rw->writers > 0 || rw->write_waiting > 0) {
        sleep(rw, &rw->lock);
    }
    
    rw->readers++;
    
    release(&rw->lock);
}

// 释放读锁
void rwlock_read_unlock(struct rwlock *rw) {
    acquire(&rw->lock);
    
    rw->readers--;
    
    // 如果是最后一个读者，唤醒等待的写者
    if(rw->readers == 0) {
        wakeup(rw);
    }
    
    release(&rw->lock);
}

// 获取写锁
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

// 释放写锁
void rwlock_write_unlock(struct rwlock *rw) {
    acquire(&rw->lock);
    
    rw->writers = 0;
    
    // 唤醒所有等待的进程（读者和写者）
    wakeup(rw);
    
    release(&rw->lock);
}
