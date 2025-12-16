/**
 * bio.h - 块I/O和缓存层头文件
 * 
 * 提供磁盘块的缓存管理，使用LRU替换策略
 */

#ifndef _BIO_H_
#define _BIO_H_

#include "types.h"
#include "fs/fs.h"

/**
 * 块缓冲区结构
 * 管理一个磁盘块的内存副本
 */
struct buf {
    int valid;               // 缓冲区包含有效数据
    int disk;                // 缓冲区需要写回磁盘
    uint32 dev;              // 设备号
    uint32 blockno;          // 块号
    uint32 refcnt;           // 引用计数
    struct buf *prev;        // LRU链表前驱
    struct buf *next;        // LRU链表后继
    uint8 data[BSIZE];       // 数据缓冲区
};

// 块缓存操作
void bio_init(void);
struct buf* bread(uint32 dev, uint32 blockno);
void bwrite(struct buf *b);
void brelse(struct buf *b);
void bpin(struct buf *b);
void bunpin(struct buf *b);

#endif // _BIO_H_
