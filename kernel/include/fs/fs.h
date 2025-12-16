/**
 * fs.h - 文件系统核心数据结构定义
 * 
 * 实现一个简化的日志文件系统，参考xv6的设计
 * 
 * 磁盘布局：
 * [ boot block | super block | log | inode blocks | free bit map | data blocks ]
 * [     0      |      1       | 2-31|    32-...    |     ...      |     ...      ]
 */

#ifndef _FS_H_
#define _FS_H_

#include "types.h"

// 文件系统参数
#define BLOCK_SIZE      4096        // 块大小（字节）
#define BSIZE           BLOCK_SIZE  // 兼容别名
#define FSMAGIC         0x10203040  // 文件系统魔数
#define ROOTINO         1           // 根目录的inode号

// inode参数
#define NDIRECT         12          // 直接块数量
#define NINDIRECT       (BSIZE / sizeof(uint32))  // 间接块指针数量
#define MAXFILE         (NDIRECT + NINDIRECT)     // 最大文件块数

// 目录参数
#define DIRSIZ          14          // 目录项文件名最大长度

// 文件类型
#define T_DIR           1           // 目录
#define T_FILE          2           // 普通文件
#define T_DEVICE        3           // 设备文件

/**
 * 超级块 - 描述文件系统布局
 * 位于磁盘的第1块
 */
struct superblock {
    uint32 magic;        // 必须是 FSMAGIC
    uint32 size;         // 文件系统总块数
    uint32 nblocks;      // 数据块数量
    uint32 ninodes;      // inode数量
    uint32 nlog;         // 日志块数量
    uint32 logstart;     // 日志区起始块号
    uint32 inodestart;   // inode区起始块号
    uint32 bmapstart;    // 位图区起始块号
};

/**
 * 磁盘上的inode结构 (dinode)
 * 每个inode占64字节
 */
struct dinode {
    int16 type;              // 文件类型 (T_FILE, T_DIR, T_DEVICE)
    int16 major;             // 主设备号 (仅T_DEVICE)
    int16 minor;             // 次设备号 (仅T_DEVICE)
    int16 nlink;             // 硬链接计数
    uint32 size;             // 文件大小（字节）
    uint32 addrs[NDIRECT+1]; // 数据块地址（最后一个是间接块）
};

/**
 * 内存中的inode结构
 * 包含磁盘inode的内容以及缓存管理信息
 */
struct inode {
    uint32 dev;              // 设备号
    uint32 inum;             // inode号
    int ref;                 // 引用计数
    int valid;               // inode是否已从磁盘加载
    
    // 从磁盘dinode复制的内容
    int16 type;
    int16 major;
    int16 minor;
    int16 nlink;
    uint32 size;
    uint32 addrs[NDIRECT+1];
};

/**
 * 目录项结构
 */
struct dirent {
    uint16 inum;             // inode号，0表示未使用
    char name[DIRSIZ];       // 文件名
};

// 每个块能容纳的inode数量
#define IPB           (BSIZE / sizeof(struct dinode))

// 块号转换为inode所在的块号
#define IBLOCK(i, sb)     ((i) / IPB + sb.inodestart)

// 每个块能容纳的位图位数
#define BPB           (BSIZE * 8)

// 块号转换为位图块号
#define BBLOCK(b, sb) ((b)/BPB + sb.bmapstart)

// 目录项大小
#define DIRENT_SIZE   sizeof(struct dirent)

// 文件系统函数声明

// 初始化和挂载
void fs_init(int dev);
void fs_read_sb(int dev, struct superblock *sb);

// inode操作
struct inode* ialloc(uint32 dev, int16 type);
struct inode* iget(uint32 dev, uint32 inum);
struct inode* idup(struct inode *ip);
void ilock(struct inode *ip);
void iunlock(struct inode *ip);
void iput(struct inode *ip);
void iunlockput(struct inode *ip);
void iupdate(struct inode *ip);
void itrunc(struct inode *ip);
int readi(struct inode *ip, uint64 dst, uint32 off, uint32 n);
int writei(struct inode *ip, uint64 src, uint32 off, uint32 n);

// 块操作
uint32 balloc(uint32 dev);
void bfree(uint32 dev, uint32 b);

// 目录操作
struct inode* dirlookup(struct inode *dp, char *name, uint32 *poff);
int dirlink(struct inode *dp, char *name, uint32 inum);

// 路径解析
struct inode* namei(char *path);
struct inode* nameiparent(char *path, char *name);

#endif // _FS_H_
