/**
 * file.c - 文件描述符层实现
 * 
 * 管理打开文件表和文件描述符
 */

#include "types.h"
#include "param.h"
#include "sync/spinlock.h"
#include "fs/file.h"
#include "fs/fs.h"
#include "fs/log.h"
#include "lib/printf.h"
#include "defs.h"

struct {
    struct spinlock lock;
    struct file file[NFILE];
} ftable;

/**
 * 初始化文件表
 */
void file_init(void) {
    initlock(&ftable.lock, "ftable");
    printf("[FILE] File table initialized\n");
}

/**
 * 分配一个文件结构
 */
struct file* filealloc(void) {
    struct file *f;
    
    acquire(&ftable.lock);
    for (f = ftable.file; f < ftable.file + NFILE; f++) {
        if (f->ref == 0) {
            f->ref = 1;
            release(&ftable.lock);
            return f;
        }
    }
    release(&ftable.lock);
    return 0;
}

/**
 * 增加文件引用计数
 */
struct file* filedup(struct file *f) {
    acquire(&ftable.lock);
    if (f->ref < 1)
        panic("filedup");
    f->ref++;
    release(&ftable.lock);
    return f;
}

/**
 * 关闭文件
 * 减少引用计数，如果为0则释放
 */
void fileclose(struct file *f) {
    struct file ff;
    
    acquire(&ftable.lock);
    if (f->ref < 1)
        panic("fileclose");
    if (--f->ref > 0) {
        release(&ftable.lock);
        return;
    }
    ff = *f;
    f->ref = 0;
    f->type = FD_NONE;
    release(&ftable.lock);
    
    if (ff.type == FD_INODE) {
        begin_op();
        iput(ff.ip);
        end_op();
    }
}

/**
 * 从文件读取数据
 */
int fileread(struct file *f, uint64 addr, int n) {
    int r = 0;
    
    if (f->readable == 0)
        return -1;
    
    if (f->type == FD_INODE) {
        ilock(f->ip);
        if ((r = readi(f->ip, addr, f->off, n)) > 0)
            f->off += r;
        iunlock(f->ip);
        return r;
    }
    panic("fileread");
}

/**
 * 向文件写入数据
 */
int filewrite(struct file *f, uint64 addr, int n) {
    int r, ret = 0;
    
    if (f->writable == 0)
        return -1;
    
    if (f->type == FD_INODE) {
        // 写入不超过日志大小的数据
        int max = ((LOGSIZE - 1 - 1 - 2) / 2) * BSIZE;
        int i = 0;
        while (i < n) {
            int n1 = n - i;
            if (n1 > max)
                n1 = max;
            
            begin_op();
            ilock(f->ip);
            if ((r = writei(f->ip, addr + i, f->off, n1)) > 0)
                f->off += r;
            iunlock(f->ip);
            end_op();
            
            if (r < 0)
                break;
            if (r != n1)
                panic("short filewrite");
            i += r;
        }
        ret = (i == n ? n : -1);
        return ret;
    }
    panic("filewrite");
}
