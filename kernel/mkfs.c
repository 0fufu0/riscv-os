/**
 * mkfs.c - 文件系统格式化工具
 * 
 * 在主机上运行，格式化fs.img文件，创建文件系统布局
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <assert.h>

// 文件系统参数（必须与内核中定义一致）
#define BSIZE 4096                   // 块大小（与内核BLOCK_SIZE一致）
#define FSSIZE 10000                 // 文件系统总块数
#define FSMAGIC 0x10203040           // 文件系统魔数

#define NDIRECT 12                   // 直接块数
#define NINDIRECT (BSIZE / sizeof(uint32_t))  // 间接块指针数
#define MAXFILE (NDIRECT + NINDIRECT)         // 最大文件块数

#define NINODES 200                  // inode数量
#define IPB (BSIZE / sizeof(struct dinode))   // 每块inode数
#define IBLOCK(i, sb) ((i) / IPB + sb.inodestart)  // inode所在块号

#define BPB (BSIZE * 8)              // 每块位图管理的块数
#define BBLOCK(b, sb) ((b)/BPB + sb.bmapstart)    // 块位图所在块号

#define DIRSIZ 14                    // 目录名最大长度

// 磁盘inode结构
struct dinode {
    int16_t type;                    // 文件类型
    int16_t major;                   // 主设备号
    int16_t minor;                   // 次设备号
    int16_t nlink;                   // 硬链接计数
    uint32_t size;                   // 文件大小
    uint32_t addrs[NDIRECT+1];       // 数据块地址
};

// 目录项结构
struct dirent {
    uint16_t inum;                   // inode号
    char name[DIRSIZ];               // 文件名
};

// 超级块结构
struct superblock {
    uint32_t magic;                  // 魔数
    uint32_t size;                   // 文件系统总块数
    uint32_t nblocks;                // 数据块数量
    uint32_t ninodes;                // inode数量
    uint32_t nlog;                   // 日志块数量
    uint32_t logstart;               // 日志区起始块号
    uint32_t inodestart;             // inode区起始块号
    uint32_t bmapstart;              // 位图区起始块号
};

// 文件类型
#define T_DIR  1   // 目录
#define T_FILE 2   // 文件
#define T_DEV  3   // 设备

int nbitmap = FSSIZE/(BSIZE*8) + 1;
int ninodeblocks = NINODES / IPB + 1;
int nlog = 30;  // 日志块数量
int nmeta;      // 元数据块数量(boot + sb + nlog + inode + bitmap)
int nblocks;    // 数据块数量

int fsfd;
struct superblock sb;
char zeroes[BSIZE];
uint32_t freeinode = 1;
uint32_t freeblock;

void wsect(uint32_t, void*);
void winode(uint32_t, struct dinode*);
void rinode(uint32_t inum, struct dinode *ip);
void rsect(uint32_t sec, void *buf);
uint32_t ialloc(uint16_t type);
void balloc(int);
void iappend(uint32_t inum, void *p, int n);

/**
 * 写入一个扇区（这里等于一个块）
 */
void wsect(uint32_t sec, void *buf) {
    if (lseek(fsfd, sec * BSIZE, 0) != sec * BSIZE) {
        perror("lseek");
        exit(1);
    }
    if (write(fsfd, buf, BSIZE) != BSIZE) {
        perror("write");
        exit(1);
    }
}

/**
 * 读取一个扇区
 */
void rsect(uint32_t sec, void *buf) {
    if (lseek(fsfd, sec * BSIZE, 0) != sec * BSIZE) {
        perror("lseek");
        exit(1);
    }
    if (read(fsfd, buf, BSIZE) != BSIZE) {
        perror("read");
        exit(1);
    }
}

/**
 * 写入inode到磁盘
 */
void winode(uint32_t inum, struct dinode *ip) {
    char buf[BSIZE];
    uint32_t bn;
    struct dinode *dip;

    bn = IBLOCK(inum, sb);
    rsect(bn, buf);
    dip = ((struct dinode*)buf) + (inum % IPB);
    *dip = *ip;
    wsect(bn, buf);
}

/**
 * 从磁盘读取inode
 */
void rinode(uint32_t inum, struct dinode *ip) {
    char buf[BSIZE];
    uint32_t bn;
    struct dinode *dip;

    bn = IBLOCK(inum, sb);
    rsect(bn, buf);
    dip = ((struct dinode*)buf) + (inum % IPB);
    *ip = *dip;
}

/**
 * 分配一个inode
 */
uint32_t ialloc(uint16_t type) {
    uint32_t inum = freeinode++;
    struct dinode din;

    memset(&din, 0, sizeof(din));
    din.type = type;
    din.nlink = 1;
    din.size = 0;
    winode(inum, &din);
    return inum;
}

/**
 * 标记块已使用
 */
void balloc(int used) {
    uint8_t buf[BSIZE];
    int i;

    printf("balloc: first %d blocks have been allocated\n", used);
    assert(used < BSIZE * 8);
    memset(buf, 0, BSIZE);
    for (i = 0; i < used; i++) {
        buf[i/8] = buf[i/8] | (0x1 << (i%8));
    }
    printf("balloc: write bitmap block at sector %d\n", sb.bmapstart);
    wsect(sb.bmapstart, buf);
}

/**
 * 向inode追加数据
 */
void iappend(uint32_t inum, void *xp, int n) {
    char *p = (char*)xp;
    uint32_t fbn, off, n1;
    struct dinode din;
    char buf[BSIZE];
    uint32_t indirect[NINDIRECT];
    uint32_t x;

    rinode(inum, &din);
    off = din.size;
    while (n > 0) {
        fbn = off / BSIZE;
        assert(fbn < MAXFILE);
        if (fbn < NDIRECT) {
            if (din.addrs[fbn] == 0) {
                din.addrs[fbn] = freeblock++;
            }
            x = din.addrs[fbn];
        } else {
            if (din.addrs[NDIRECT] == 0) {
                din.addrs[NDIRECT] = freeblock++;
            }
            rsect(din.addrs[NDIRECT], (char*)indirect);
            if (indirect[fbn - NDIRECT] == 0) {
                indirect[fbn - NDIRECT] = freeblock++;
                wsect(din.addrs[NDIRECT], (char*)indirect);
            }
            x = indirect[fbn - NDIRECT];
        }
        n1 = ((n < (BSIZE - off % BSIZE)) ? n : (BSIZE - off % BSIZE));
        rsect(x, buf);
        memcpy(buf + off % BSIZE, p, n1);
        wsect(x, buf);
        n -= n1;
        off += n1;
        p += n1;
    }
    din.size = off;
    winode(inum, &din);
}

int main(int argc, char *argv[]) {
    int i;
    uint32_t rootino;
    struct dirent de;
    char buf[BSIZE];
    struct dinode din;

    static_assert(sizeof(int) == 4, "Integers must be 4 bytes!");

    if (argc < 2) {
        fprintf(stderr, "Usage: mkfs fs.img\n");
        exit(1);
    }

    // 打开镜像文件
    fsfd = open(argv[1], O_RDWR|O_CREAT|O_TRUNC, 0666);
    if (fsfd < 0) {
        perror(argv[1]);
        exit(1);
    }

    // 计算文件系统布局
    // 1个引导块 + 1个超级块 + nlog个日志块 + ninodeblocks个inode块 + nbitmap个位图块
    nmeta = 2 + nlog + ninodeblocks + nbitmap;
    nblocks = FSSIZE - nmeta;

    sb.magic = FSMAGIC;
    sb.size = FSSIZE;
    sb.nblocks = nblocks;
    sb.ninodes = NINODES;
    sb.nlog = nlog;
    sb.logstart = 2;                              // 块0是引导块，块1是超级块
    sb.inodestart = 2 + nlog;
    sb.bmapstart = 2 + nlog + ninodeblocks;

    printf("nmeta %d (boot, super, log blocks %u inode blocks %u, bitmap blocks %u) blocks %d total %d\n",
           nmeta, nlog, ninodeblocks, nbitmap, nblocks, FSSIZE);

    freeblock = nmeta;     // 第一个空闲数据块

    // 写入空块填充镜像
    for (i = 0; i < FSSIZE; i++)
        wsect(i, zeroes);

    // 写入超级块
    memset(buf, 0, sizeof(buf));
    memcpy(buf, &sb, sizeof(sb));
    wsect(1, buf);

    // 创建根目录
    rootino = ialloc(T_DIR);
    assert(rootino == 1);  // 根目录必须是inode 1

    memset(&de, 0, sizeof(de));
    de.inum = rootino;
    strcpy(de.name, ".");
    iappend(rootino, &de, sizeof(de));

    memset(&de, 0, sizeof(de));
    de.inum = rootino;
    strcpy(de.name, "..");
    iappend(rootino, &de, sizeof(de));

    // 创建一些测试文件（可选）
    // 这里可以添加更多初始文件

    // 修正根目录的nlink和size
    rinode(rootino, &din);
    off_t off = din.size;
    off = ((off/BSIZE) + 1) * BSIZE;
    din.size = off;
    din.nlink = 2;  // 根目录的nlink应该是2（"."和自身）
    winode(rootino, &din);

    // 标记已使用的块
    balloc(freeblock);

    printf("mkfs: fs.img created successfully!\n");
    printf("Superblock info:\n");
    printf("  magic: 0x%x\n", sb.magic);
    printf("  size: %u blocks\n", sb.size);
    printf("  nblocks: %u (data blocks)\n", sb.nblocks);
    printf("  ninodes: %u\n", sb.ninodes);
    printf("  nlog: %u\n", sb.nlog);
    printf("  logstart: %u\n", sb.logstart);
    printf("  inodestart: %u\n", sb.inodestart);
    printf("  bmapstart: %u\n", sb.bmapstart);

    // 确保所有数据写入磁盘
    fsync(fsfd);
    close(fsfd);
    exit(0);
}
