/**
 * log.h - 日志系统头文件
 * 
 * 实现写前日志(Write-Ahead Logging)以保证文件系统的一致性
 * 支持事务和崩溃恢复
 */

#ifndef _LOG_H_
#define _LOG_H_

#include "types.h"
#include "fs/fs.h"
#include "fs/bio.h"
#include "sync/spinlock.h"

// 日志参数
#define LOGSIZE      30                    // 日志区块数

/**
 * 日志头结构 - 位于日志区的第一块
 */
struct logheader {
    int n;                                 // 日志中已使用的块数
    int block[LOGSIZE];                    // 每个日志块对应的实际块号
};

/**
 * 内存中的日志状态
 */
struct log {
    struct spinlock lock;
    int start;                             // 日志区起始块号
    int size;                              // 日志区大小
    int outstanding;                       // 当前正在进行的系统调用数
    int committing;                        // 是否正在提交
    int dev;                               // 设备号
    struct logheader lh;                   // 日志头
};

// 日志系统操作
void log_init(int dev, struct superblock *sb);
void begin_op(void);
void end_op(void);
void log_write(struct buf *b);

#endif // _LOG_H_
