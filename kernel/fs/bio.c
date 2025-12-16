/**
 * bio.c - 块I/O缓存层实现
 * 
 * 提供磁盘块的缓存管理，使用LRU替换策略
 * 缓存一致性通过引用计数和锁机制保证
 */

#include "types.h"
#include "param.h"
#include "sync/spinlock.h"
#include "fs/bio.h"
#include "fs/fs.h"
#include "driver/virtio.h"
#include "lib/printf.h"
#include "defs.h"

#define NBUF 30  // 缓冲区数量

struct {
    struct spinlock lock;
    struct buf buf[NBUF];
    
    // 双向循环LRU链表
    struct buf head;
} bcache;

/**
 * 初始化块缓存
 */
void bio_init(void) {
    struct buf *b;
    
    initlock(&bcache.lock, "bcache");
    
    // 创建双向循环链表
    bcache.head.prev = &bcache.head;
    bcache.head.next = &bcache.head;
    for (b = bcache.buf; b < bcache.buf + NBUF; b++) {
        b->next = bcache.head.next;
        b->prev = &bcache.head;
        bcache.head.next->prev = b;
        bcache.head.next = b;
    }
    
    printf("[BIO] Buffer cache initialized with %d buffers\n", NBUF);
}

/**
 * 在缓存中查找块，如果不存在则分配
 */
static struct buf* bget(uint32 dev, uint32 blockno) {
    struct buf *b;
    
    acquire(&bcache.lock);
    
    // 块是否已缓存？
    for (b = bcache.head.next; b != &bcache.head; b = b->next) {
        if (b->dev == dev && b->blockno == blockno) {
            b->refcnt++;
            release(&bcache.lock);
            return b;
        }
    }
    
    // 未缓存，回收最近最少使用的未被引用的缓冲区
    for (b = bcache.head.prev; b != &bcache.head; b = b->prev) {
        if (b->refcnt == 0) {
            b->dev = dev;
            b->blockno = blockno;
            b->valid = 0;
            b->refcnt = 1;
            release(&bcache.lock);
            return b;
        }
    }
    
    panic("bget: no buffers");
}

/**
 * 读取磁盘块到缓冲区
 * 返回包含块内容的锁定缓冲区
 */
struct buf* bread(uint32 dev, uint32 blockno) {
    struct buf *b;
    
    printf("[BIO] bread: dev=%d block=%d\n", dev, blockno);
    b = bget(dev, blockno);
    printf("[BIO] bget returned, valid=%d\n", b->valid);
    if (!b->valid) {
        printf("[BIO] Block not valid, reading from disk...\n");
        virtio_disk_rw(b, 0);  // 读取
        printf("[BIO] Disk read complete\n");
        b->valid = 1;
    }
    printf("[BIO] bread returning\n");
    return b;
}

/**
 * 将缓冲区内容写入磁盘
 */
void bwrite(struct buf *b) {
    if (b->refcnt < 1)
        panic("bwrite");
    virtio_disk_rw(b, 1);  // 写入
}

/**
 * 释放缓冲区
 * 将缓冲区移到LRU链表头部
 */
void brelse(struct buf *b) {
    if (b->refcnt < 1)
        panic("brelse");
    
    acquire(&bcache.lock);
    b->refcnt--;
    if (b->refcnt == 0) {
        // 缓冲区不再使用，移到链表头部（最近使用）
        b->next->prev = b->prev;
        b->prev->next = b->next;
        b->next = bcache.head.next;
        b->prev = &bcache.head;
        bcache.head.next->prev = b;
        bcache.head.next = b;
    }
    
    release(&bcache.lock);
}

/**
 * 增加引用计数（pin）
 */
void bpin(struct buf *b) {
    acquire(&bcache.lock);
    b->refcnt++;
    release(&bcache.lock);
}

/**
 * 减少引用计数（unpin）
 */
void bunpin(struct buf *b) {
    acquire(&bcache.lock);
    b->refcnt--;
    release(&bcache.lock);
}
