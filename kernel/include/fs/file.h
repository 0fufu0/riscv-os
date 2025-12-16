/**
 * file.h - 文件描述符和文件系统调用头文件
 */

#ifndef _FILE_H_
#define _FILE_H_

#include "types.h"
#include "fs/fs.h"

// 文件操作标志
#define O_RDONLY  0x000
#define O_WRONLY  0x001
#define O_RDWR    0x002
#define O_CREATE  0x200
#define O_TRUNC   0x400

// 最大打开文件数
#define NFILE     100
#define NOFILE    16     // 每个进程最大打开文件数

/**
 * 打开文件结构
 */
struct file {
    int type;            // FD_NONE, FD_PIPE, FD_INODE, FD_DEVICE
    int ref;             // 引用计数
    char readable;       // 可读
    char writable;       // 可写
    struct inode *ip;    // FD_INODE和FD_DEVICE时指向inode
    uint32 off;          // FD_INODE时的偏移量
};

// 文件类型
#define FD_NONE     0
#define FD_PIPE     1
#define FD_INODE    2
#define FD_DEVICE   3

// 文件操作
struct file* filealloc(void);
struct file* filedup(struct file *f);
void fileclose(struct file *f);
int fileread(struct file *f, uint64 addr, int n);
int filewrite(struct file *f, uint64 addr, int n);
int filestat(struct file *f, uint64 addr);

// 文件系统初始化
void file_init(void);

#endif // _FILE_H_
