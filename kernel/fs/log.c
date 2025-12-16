/**
 * log.c - 日志系统实现
 * 
 * 实现写前日志(Write-Ahead Logging, WAL)
 * 保证文件系统在崩溃后的一致性
 * 
 * 日志工作流程：
 * 1. begin_op() - 开始一个文件系统操作
 * 2. log_write() - 记录要修改的块
 * 3. end_op() - 提交操作到磁盘
 * 
 * 恢复流程：
 * - 启动时调用recover_from_log()检查并重放日志
 */

#include "types.h"
#include "param.h"
#include "sync/spinlock.h"
#include "fs/log.h"
#include "fs/bio.h"
#include "fs/fs.h"
#include "lib/printf.h"
#include "defs.h"

// 全局日志状态
struct log log;

/**
 * 从磁盘读取日志头
 */
static void read_head(void) {
    struct buf *buf = bread(log.dev, log.start);
    struct logheader *lh = (struct logheader*)(buf->data);
    int i;
    log.lh.n = lh->n;
    for (i = 0; i < log.lh.n; i++) {
        log.lh.block[i] = lh->block[i];
    }
    brelse(buf);
}

/**
 * 将日志头写入磁盘
 */
static void write_head(void) {
    struct buf *buf = bread(log.dev, log.start);
    struct logheader *hb = (struct logheader*)(buf->data);
    int i;
    hb->n = log.lh.n;
    for (i = 0; i < log.lh.n; i++) {
        hb->block[i] = log.lh.block[i];
    }
    bwrite(buf);
    brelse(buf);
}

/**
 * 将日志中的块复制到目标位置
 */
static void install_trans(int recovering) {
    int tail;
    
    for (tail = 0; tail < log.lh.n; tail++) {
        struct buf *lbuf = bread(log.dev, log.start + tail + 1); // 读日志块
        struct buf *dbuf = bread(log.dev, log.lh.block[tail]);   // 读目标块
        memmove(dbuf->data, lbuf->data, BSIZE);  // 复制块内容
        bwrite(dbuf);  // 写入目标位置
        if (recovering == 0)
            bunpin(dbuf);
        brelse(lbuf);
        brelse(dbuf);
    }
}

/**
 * 从日志恢复
 * 在系统启动时调用
 */
static void recover_from_log(void) {
    read_head();
    install_trans(1);  // 如果已提交，复制到目标位置
    log.lh.n = 0;
    write_head();  // 清空日志
}

/**
 * 初始化日志系统
 */
void log_init(int dev, struct superblock *sb) {
    if (sizeof(struct logheader) >= BSIZE)
        panic("initlog: too big logheader");
    
    initlock(&log.lock, "log");
    log.start = sb->logstart;
    log.size = sb->nlog;
    log.dev = dev;
    recover_from_log();
    
    printf("[LOG] Log system initialized (start=%d, size=%d)\n", 
           log.start, log.size);
}

/**
 * 提交事务到磁盘
 * 调用者必须持有log.lock
 */
static void commit(void) {
    if (log.lh.n > 0) {
        write_head();       // 写入日志头到磁盘
        install_trans(0);   // 复制到目标位置
        log.lh.n = 0;
        write_head();       // 清空日志头
    }
}

/**
 * 开始一个文件系统操作
 */
void begin_op(void) {
    acquire(&log.lock);
    while (1) {
        if (log.committing) {
            // 正在提交，等待
            // sleep(&log, &log.lock);  // 简化版：不实现sleep
            release(&log.lock);
            acquire(&log.lock);
        } else if (log.lh.n + (log.outstanding + 1) * LOGSIZE > LOGSIZE) {
            // 日志空间不足
            // sleep(&log, &log.lock);  // 简化版：不实现sleep
            release(&log.lock);
            acquire(&log.lock);
        } else {
            log.outstanding += 1;
            release(&log.lock);
            break;
        }
    }
}

/**
 * 结束一个文件系统操作
 * 如果这是最后一个操作，提交事务
 */
void end_op(void) {
    int do_commit = 0;
    
    acquire(&log.lock);
    log.outstanding -= 1;
    if (log.committing)
        panic("log.committing");
    if (log.outstanding == 0) {
        do_commit = 1;
        log.committing = 1;
    } else {
        // 唤醒等待begin_op的进程
        // wakeup(&log);  // 简化版：不实现wakeup
    }
    release(&log.lock);
    
    if (do_commit) {
        // 执行提交
        commit();
        acquire(&log.lock);
        log.committing = 0;
        // wakeup(&log);  // 简化版：不实现wakeup
        release(&log.lock);
    }
}

/**
 * 记录块写入操作到日志
 * 调用者已修改了b->data，并且还要继续使用它
 */
void log_write(struct buf *b) {
    int i;
    
    acquire(&log.lock);
    if (log.lh.n >= LOGSIZE || log.lh.n >= log.size - 1)
        panic("too big a transaction");
    if (log.outstanding < 1)
        panic("log_write outside of trans");
    
    // 检查块是否已经在日志中
    for (i = 0; i < log.lh.n; i++) {
        if (log.lh.block[i] == b->blockno)
            break;
    }
    log.lh.block[i] = b->blockno;
    if (i == log.lh.n) {
        bpin(b);
        log.lh.n++;
    }
    release(&log.lock);
}
