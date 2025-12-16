#ifndef _SYSCALL_H_
#define _SYSCALL_H_

#include "types.h"

// 系统调用号定义
#define SYS_fork    1
#define SYS_exit    2
#define SYS_wait    3
#define SYS_pipe    4
#define SYS_read    5
#define SYS_kill    6
#define SYS_exec    7
#define SYS_fstat   8
#define SYS_chdir   9
#define SYS_dup     10
#define SYS_getpid  11
#define SYS_sbrk    12
#define SYS_sleep   13
#define SYS_uptime  14
#define SYS_open    15
#define SYS_write   16
#define SYS_mknod   17
#define SYS_unlink  18
#define SYS_link    19
#define SYS_mkdir   20
#define SYS_close   21

// 系统调用描述符
struct syscall_desc {
    int (*func)(void);     // 实现函数
    char *name;            // 系统调用名称
    int arg_count;         // 参数个数
};

// 系统调用分发器
void syscall(void);

// 参数提取辅助函数
int argint(int n, int *ip);
int argaddr(int n, uint64 *addr);
int argstr(int n, char *buf, int max);

// 用户内存访问
int copyout(pagetable_t pagetable, uint64 dstva, char *src, uint64 len);
int copyin(pagetable_t pagetable, char *dst, uint64 srcva, uint64 len);
int copyinstr(pagetable_t pagetable, char *dst, uint64 srcva, uint64 max);

// 系统调用实现函数声明
// 进程控制类
int sys_fork(void);
int sys_exit(void);
int sys_wait(void);
int sys_kill(void);
int sys_getpid(void);

// 文件操作类
int sys_read(void);
int sys_write(void);
int sys_open(void);
int sys_close(void);
int sys_mkdir(void);
int sys_unlink(void);

// 内存管理类
int sys_sbrk(void);

// 时间相关
int sys_sleep(void);
int sys_uptime(void);

#endif // _SYSCALL_H_
