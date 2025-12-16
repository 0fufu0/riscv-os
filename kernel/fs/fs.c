/**
 * fs.c - 文件系统核心实现
 * 
 * 实现inode管理、块分配、目录操作等核心功能
 */

#include "types.h"
#include "param.h"
#include "sync/spinlock.h"
#include "fs/fs.h"
#include "fs/bio.h"
#include "fs/log.h"
#include "lib/printf.h"
#include "defs.h"

// 超级块
struct superblock sb;

// inode缓存
#define NINODE 50
struct {
    struct spinlock lock;
    struct inode inode[NINODE];
} icache;

/**
 * 读取超级块
 */
void fs_read_sb(int dev, struct superblock *sb) {
    struct buf *bp;
    
    printf("[FS] Reading superblock from device %d, block 1...\n", dev);
    bp = bread(dev, 1);
    printf("[FS] Superblock read, copying data...\n");
    memmove(sb, bp->data, sizeof(*sb));
    printf("[FS] Superblock copied, releasing buffer...\n");
    brelse(bp);
    printf("[FS] Superblock read complete\n");
}

/**
 * 初始化文件系统
 */
void fs_init(int dev) {
    fs_read_sb(dev, &sb);
    if (sb.magic != FSMAGIC)
        panic("invalid file system");
    
    initlock(&icache.lock, "icache");
    
    printf("[FS] File system initialized\n");
    printf("     Total blocks: %d\n", sb.size);
    printf("     Data blocks: %d\n", sb.nblocks);
    printf("     Inodes: %d\n", sb.ninodes);
    printf("     Log blocks: %d\n", sb.nlog);
}

// ============= 块分配 =============

/**
 * 将0位块位图索引
 */
static void bzero(int dev, int bno) {
    struct buf *bp;
    
    bp = bread(dev, bno);
    memset(bp->data, 0, BSIZE);
    log_write(bp);
    brelse(bp);
}

/**
 * 分配一个磁盘块
 * 返回块号
 */
uint32 balloc(uint32 dev) {
    int b, bi, m;
    struct buf *bp;
    
    bp = 0;
    for (b = 0; b < sb.size; b += BPB) {
        bp = bread(dev, BBLOCK(b, sb));
        for (bi = 0; bi < BPB && b + bi < sb.size; bi++) {
            m = 1 << (bi % 8);
            if ((bp->data[bi/8] & m) == 0) {  // 位为0表示空闲
                bp->data[bi/8] |= m;  // 标记为已使用
                log_write(bp);
                brelse(bp);
                bzero(dev, b + bi);
                return b + bi;
            }
        }
        brelse(bp);
    }
    panic("balloc: out of blocks");
}

/**
 * 释放一个磁盘块
 */
void bfree(uint32 dev, uint32 b) {
    struct buf *bp;
    int bi, m;
    
    bp = bread(dev, BBLOCK(b, sb));
    bi = b % BPB;
    m = 1 << (bi % 8);
    if ((bp->data[bi/8] & m) == 0)
        panic("freeing free block");
    bp->data[bi/8] &= ~m;
    log_write(bp);
    brelse(bp);
}

// ============= inode操作 =============

/**
 * 分配一个inode
 * 返回新分配的inode
 */
struct inode* ialloc(uint32 dev, int16 type) {
    int inum;
    struct buf *bp;
    struct dinode *dip;
    
    for (inum = 1; inum < sb.ninodes; inum++) {
        bp = bread(dev, IBLOCK(inum, sb));
        dip = (struct dinode*)bp->data + inum % IPB;
        if (dip->type == 0) {  // 空闲inode
            memset(dip, 0, sizeof(*dip));
            dip->type = type;
            log_write(bp);
            brelse(bp);
            return iget(dev, inum);
        }
        brelse(bp);
    }
    panic("ialloc: no inodes");
}

/**
 * 在inode缓存中查找inode
 * 如果不在缓存中，分配一个缓存项
 */
struct inode* iget(uint32 dev, uint32 inum) {
    struct inode *ip, *empty;
    
    acquire(&icache.lock);
    
    // 是否已在缓存中？
    empty = 0;
    for (ip = &icache.inode[0]; ip < &icache.inode[NINODE]; ip++) {
        if (ip->ref > 0 && ip->dev == dev && ip->inum == inum) {
            ip->ref++;
            release(&icache.lock);
            return ip;
        }
        if (empty == 0 && ip->ref == 0)  // 记住空闲槽位
            empty = ip;
    }
    
    // 分配新的缓存项
    if (empty == 0)
        panic("iget: no inodes");
    
    ip = empty;
    ip->dev = dev;
    ip->inum = inum;
    ip->ref = 1;
    ip->valid = 0;
    release(&icache.lock);
    
    return ip;
}

/**
 * 复制inode引用
 */
struct inode* idup(struct inode *ip) {
    acquire(&icache.lock);
    ip->ref++;
    release(&icache.lock);
    return ip;
}

/**
 * 从磁盘读取inode
 * 调用者必须持有ip->lock
 */
void ilock(struct inode *ip) {
    struct buf *bp;
    struct dinode *dip;
    
    if (ip == 0 || ip->ref < 1)
        panic("ilock");
    
    if (ip->valid == 0) {
        uint32 blockno = IBLOCK(ip->inum, sb);
        bp = bread(ip->dev, blockno);
        dip = (struct dinode*)bp->data + ip->inum % IPB;
        ip->type = dip->type;
        ip->major = dip->major;
        ip->minor = dip->minor;
        ip->nlink = dip->nlink;
        ip->size = dip->size;
        memmove(ip->addrs, dip->addrs, sizeof(ip->addrs));
        brelse(bp);
        ip->valid = 1;
        if (ip->type == 0)
            panic("ilock: no type");
    }
}

/**
 * 解锁inode
 */
void iunlock(struct inode *ip) {
    if (ip == 0 || ip->ref < 1)
        panic("iunlock");
}

/**
 * 释放inode引用
 * 如果这是最后一个引用且inode没有链接，释放inode和它的数据块
 */
void iput(struct inode *ip) {
    acquire(&icache.lock);
    
    if (ip->ref == 1 && ip->valid && ip->nlink == 0) {
        // inode没有链接且没有其他引用：截断并释放
        
        // 需要先释放icache.lock，因为itrunc会获取日志锁
        release(&icache.lock);
        
        itrunc(ip);
        ip->type = 0;
        iupdate(ip);
        ip->valid = 0;
        
        acquire(&icache.lock);
    }
    
    ip->ref--;
    release(&icache.lock);
}

/**
 * 解锁并释放inode
 */
void iunlockput(struct inode *ip) {
    iunlock(ip);
    iput(ip);
}

/**
 * 将inode写回磁盘
 */
void iupdate(struct inode *ip) {
    struct buf *bp;
    struct dinode *dip;
    
    uint32 blockno = IBLOCK(ip->inum, sb);
    bp = bread(ip->dev, blockno);
    dip = (struct dinode*)bp->data + ip->inum % IPB;
    dip->type = ip->type;
    dip->major = ip->major;
    dip->minor = ip->minor;
    dip->nlink = ip->nlink;
    dip->size = ip->size;
    memmove(dip->addrs, ip->addrs, sizeof(ip->addrs));
    log_write(bp);
    brelse(bp);
}

/**
 * 获取inode的第n个数据块的块号
 * 如果没有分配，则分配
 */
static uint32 bmap(struct inode *ip, uint32 bn) {
    uint32 addr, *a;
    struct buf *bp;
    
    if (bn < NDIRECT) {
        if ((addr = ip->addrs[bn]) == 0)
            ip->addrs[bn] = addr = balloc(ip->dev);
        return addr;
    }
    bn -= NDIRECT;
    
    if (bn < NINDIRECT) {
        // 加载间接块
        if ((addr = ip->addrs[NDIRECT]) == 0)
            ip->addrs[NDIRECT] = addr = balloc(ip->dev);
        bp = bread(ip->dev, addr);
        a = (uint32*)bp->data;
        if ((addr = a[bn]) == 0) {
            a[bn] = addr = balloc(ip->dev);
            log_write(bp);
        }
        brelse(bp);
        return addr;
    }
    
    panic("bmap: out of range");
}

/**
 * 截断inode，释放所有数据块
 */
void itrunc(struct inode *ip) {
    int i, j;
    struct buf *bp;
    uint32 *a;
    
    for (i = 0; i < NDIRECT; i++) {
        if (ip->addrs[i]) {
            bfree(ip->dev, ip->addrs[i]);
            ip->addrs[i] = 0;
        }
    }
    
    if (ip->addrs[NDIRECT]) {
        bp = bread(ip->dev, ip->addrs[NDIRECT]);
        a = (uint32*)bp->data;
        for (j = 0; j < NINDIRECT; j++) {
            if (a[j])
                bfree(ip->dev, a[j]);
        }
        brelse(bp);
        bfree(ip->dev, ip->addrs[NDIRECT]);
        ip->addrs[NDIRECT] = 0;
    }
    
    ip->size = 0;
    iupdate(ip);
}

/**
 * 从inode读取数据
 */
int readi(struct inode *ip, uint64 dst, uint32 off, uint32 n) {
    uint32 tot, m;
    struct buf *bp;
    
    if (off > ip->size || off + n < off)
        return 0;
    if (off + n > ip->size)
        n = ip->size - off;
    
    for (tot = 0; tot < n; tot += m, off += m, dst += m) {
        bp = bread(ip->dev, bmap(ip, off / BSIZE));
        m = BSIZE - off % BSIZE;
        if (n - tot < m)
            m = n - tot;
        memmove((void*)dst, bp->data + (off % BSIZE), m);
        brelse(bp);
    }
    return n;
}

/**
 * 向inode写入数据
 */
int writei(struct inode *ip, uint64 src, uint32 off, uint32 n) {
    uint32 tot, m;
    struct buf *bp;
    
    if (off > ip->size || off + n < off)
        return -1;
    if (off + n > MAXFILE * BSIZE)
        return -1;
    
    for (tot = 0; tot < n; tot += m, off += m, src += m) {
        bp = bread(ip->dev, bmap(ip, off / BSIZE));
        m = BSIZE - off % BSIZE;
        if (n - tot < m)
            m = n - tot;
        memmove(bp->data + (off % BSIZE), (void*)src, m);
        log_write(bp);
        brelse(bp);
    }
    
    if (off > ip->size)
        ip->size = off;
    
    iupdate(ip);
    
    return n;
}

// ============= 目录操作 =============

/**
 * 比较字符串
 */
static int strncmp(const char *p, const char *q, uint32 n) {
    while (n > 0 && *p && *p == *q)
        n--, p++, q++;
    if (n == 0)
        return 0;
    return (uint8)*p - (uint8)*q;
}

/**
 * 获取字符串长度
 */
static int strlen(const char *s) {
    int n;
    for (n = 0; s[n]; n++)
        ;
    return n;
}

/**
 * 字符串复制（有长度限制）
 */
static char* strncpy(char *s, const char *t, int n) {
    char *os;
    
    os = s;
    while (n-- > 0 && (*s++ = *t++) != 0)
        ;
    while (n-- > 0)
        *s++ = 0;
    return os;
}

/**
 * 在目录中查找名为name的项
 * 如果找到，设置*poff为目录项的字节偏移
 */
struct inode* dirlookup(struct inode *dp, char *name, uint32 *poff) {
    uint32 off, inum;
    struct dirent de;
    
    if (dp->type != T_DIR)
        panic("dirlookup not DIR");
    
    for (off = 0; off < dp->size; off += sizeof(de)) {
        if (readi(dp, (uint64)&de, off, sizeof(de)) != sizeof(de))
            panic("dirlookup read");
        if (de.inum == 0)
            continue;
        if (strncmp(name, de.name, DIRSIZ) == 0) {
            // 找到了
            if (poff)
                *poff = off;
            inum = de.inum;
            return iget(dp->dev, inum);
        }
    }
    
    return 0;
}

/**
 * 向目录写入一个新项（name, inum）
 */
int dirlink(struct inode *dp, char *name, uint32 inum) {
    int off;
    struct dirent de;
    struct inode *ip;
    
    // 检查name是否已存在
    if ((ip = dirlookup(dp, name, 0)) != 0) {
        iput(ip);
        return -1;
    }
    
    // 查找空闲目录项
    for (off = 0; off < dp->size; off += sizeof(de)) {
        if (readi(dp, (uint64)&de, off, sizeof(de)) != sizeof(de))
            panic("dirlink read");
        if (de.inum == 0)
            break;
    }
    
    strncpy(de.name, name, DIRSIZ);
    de.inum = inum;
    if (writei(dp, (uint64)&de, off, sizeof(de)) != sizeof(de))
        panic("dirlink");
    
    return 0;
}

// ============= 路径解析 =============

/**
 * 复制下一个路径元素到name
 * 返回指向元素后的字符的指针
 * 例如：
 *   skipelem("a/bb/c", name) = "bb/c", name = "a"
 *   skipelem("///a//bb", name) = "bb", name = "a"
 */
static char* skipelem(char *path, char *name) {
    char *s;
    int len;
    
    while (*path == '/')
        path++;
    if (*path == 0)
        return 0;
    s = path;
    while (*path != '/' && *path != 0)
        path++;
    len = path - s;
    if (len >= DIRSIZ)
        memmove(name, s, DIRSIZ);
    else {
        memmove(name, s, len);
        name[len] = 0;
    }
    while (*path == '/')
        path++;
    return path;
}

/**
 * 查找并返回路径对应的inode
 * 如果nameiparent不为0，返回父目录的inode，并将最后一个元素复制到name
 */
static struct inode* namex(char *path, int nameiparent, char *name) {
    struct inode *ip, *next;
    
    if (*path == '/')
        ip = iget(ROOTDEV, ROOTINO);
    else
        panic("namex: relative path not supported");
    
    while ((path = skipelem(path, name)) != 0) {
        ilock(ip);
        if (ip->type != T_DIR) {
            iunlockput(ip);
            return 0;
        }
        if (nameiparent && *path == '\0') {
            // 停在父目录
            iunlock(ip);
            return ip;
        }
        if ((next = dirlookup(ip, name, 0)) == 0) {
            iunlockput(ip);
            return 0;
        }
        iunlockput(ip);
        ip = next;
    }
    if (nameiparent) {
        iput(ip);
        return 0;
    }
    return ip;
}

/**
 * 查找路径对应的inode
 */
struct inode* namei(char *path) {
    char name[DIRSIZ];
    return namex(path, 0, name);
}

/**
 * 查找路径的父目录，并将最后一个元素复制到name
 */
struct inode* nameiparent(char *path, char *name) {
    return namex(path, 1, name);
}
