#ifndef _PARAM_H_
#define _PARAM_H_

// 系统页大小（字节）[citation:7]
#define PAGE_SIZE 4096
#define PAGE_SHIFT 12

// 为了兼容性，也定义 PGSIZE
#define PGSIZE PAGE_SIZE

// 最大进程数
#define NPROC 64

// 启动的CPU核心数
#define NCPU 8

// 根文件系统设备号
#define ROOTDEV 1

#endif // _PARAM_H_