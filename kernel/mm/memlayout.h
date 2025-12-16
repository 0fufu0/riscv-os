#ifndef _MEMLAYOUT_H_
#define _MEMLAYOUT_H_

#include "types.h"

// 内核起始地址（在OpenSBI之后）
#define KERNBASE 0x80200000L
// 物理内存顶部
#define PHYSTOP (0x80000000L + 128 * 1024 * 1024) // 128MB总内存

// 设备内存映射区域
#define UART0 0x10000000L          // UART设备[citation:1]
#define VIRTIO0 0x10001000L        // VIRTIO设备[citation:1]

// 内核符号（由链接器定义）
extern char _start[];
extern char _text[];
extern char etext[];
extern char _data[];
extern char edata[];
extern char _end[];
extern char end[];

// 最大虚拟地址（Sv39方案）[citation:10]
#define MAXVA (1L << (9 + 9 + 9 + 12 - 1)) // 0x3fffffffff

#endif // _MEMLAYOUT_H_