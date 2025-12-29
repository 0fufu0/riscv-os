/**
 * syscall.c - 系统调用分发和参数处理
 * 
 * 本文件实现系统调用的核心机制：
 * 1. 系统调用分发（根据调用号调用相应函数）
 * 2. 参数提取（从trapframe中获取系统调用参数）
 * 3. 用户内存访问（安全地访问用户空间内存）
 */

#include "types.h"
#include "param.h"
#include "proc.h"
#include "syscall.h"
#include "defs.h"
#include "lib/printf.h"
#include "mm/vm.h"
#include "arch/riscv/riscv.h"

// 外部函数声明
int sys_write_new(void);  // 新的 sys_write 实现

// 调试开关
#define SYSCALL_DEBUG 0

#if SYSCALL_DEBUG
#define syscall_debug(fmt, ...) cprintf("[SYSCALL] " fmt, ##__VA_ARGS__)
#else
#define syscall_debug(fmt, ...) do {} while(0)
#endif

// 从trapframe中获取第n个系统调用参数（整数）
// 根据RISC-V调用约定，参数存放在a0-a5寄存器中
int argint(int n, int *ip)
{
    struct proc *p = myproc();
    if (p == 0 || p->trapframe == 0)
        return -1;
    
    switch (n) {
        case 0:
            *ip = p->trapframe->a0;
            break;
        case 1:
            *ip = p->trapframe->a1;
            break;
        case 2:
            *ip = p->trapframe->a2;
            break;
        case 3:
            *ip = p->trapframe->a3;
            break;
        case 4:
            *ip = p->trapframe->a4;
            break;
        case 5:
            *ip = p->trapframe->a5;
            break;
        default:
            return -1;
    }
    
    return 0;
}

// 获取第n个系统调用参数（地址/指针）
int argaddr(int n, uint64 *addr)
{
    struct proc *p = myproc();
    if (p == 0 || p->trapframe == 0)
        return -1;
    
    switch (n) {
        case 0:
            *addr = p->trapframe->a0;
            break;
        case 1:
            *addr = p->trapframe->a1;
            break;
        case 2:
            *addr = p->trapframe->a2;
            break;
        case 3:
            *addr = p->trapframe->a3;
            break;
        case 4:
            *addr = p->trapframe->a4;
            break;
        case 5:
            *addr = p->trapframe->a5;
            break;
        default:
            return -1;
    }
    
    return 0;
}

// 从用户空间复制字符串到内核空间
// 返回：成功返回0，失败返回-1
int argstr(int n, char *buf, int max)
{
    uint64 addr;
    struct proc *p = myproc();
    
    if (argaddr(n, &addr) < 0)
        return -1;
    
    return copyinstr(p->pagetable, buf, addr, max);
}

/**
 * 检查用户虚拟地址是否有效
 * 返回：有效返回0，无效返回-1
 */
static int check_user_addr(pagetable_t pagetable, uint64 va, uint64 len)
{
    // 检查地址是否在用户空间范围内
    // RISC-V Sv39: 用户空间地址范围 0 - 0x0000003FFFFFFFFF
    if (va >= (1L << (VA_BITS - 1))) {
        return -1;  // 地址太大
    }
    
    // 检查是否会溢出
    if (va + len < va) {
        return -1;  // 溢出
    }
    
    if (va + len >= (1L << (VA_BITS - 1))) {
        return -1;  // 超出用户空间
    }
    
    return 0;
}

/**
 * 从内核空间复制数据到用户空间
 * @param pagetable: 用户页表
 * @param dstva: 目标用户虚拟地址
 * @param src: 源内核地址
 * @param len: 复制长度
 * @return: 成功返回0，失败返回-1
 */
int copyout(pagetable_t pagetable, uint64 dstva, char *src, uint64 len)
{
    uint64 n, va0, pa0;
    pte_t *pte;
    
    // 检查地址有效性
    if (check_user_addr(pagetable, dstva, len) < 0)
        return -1;
    
    while (len > 0) {
        va0 = PGROUNDDOWN(dstva);
        
        // 查找页表项
        pte = walk_lookup(pagetable, va0);
        if (pte == 0 || (*pte & PTE_V) == 0 || (*pte & PTE_U) == 0 || (*pte & PTE_W) == 0) {
            return -1;  // 页面无效或不可写
        }
        
        pa0 = PTE2PA(*pte);
        
        // 计算本次复制的字节数
        n = PGSIZE - (dstva - va0);
        if (n > len)
            n = len;
        
        // 复制数据
        memmove((void *)(pa0 + (dstva - va0)), src, n);
        
        len -= n;
        src += n;
        dstva = va0 + PGSIZE;
    }
    
    return 0;
}

/**
 * 从用户空间复制数据到内核空间
 * @param pagetable: 用户页表
 * @param dst: 目标内核地址
 * @param srcva: 源用户虚拟地址
 * @param len: 复制长度
 * @return: 成功返回0，失败返回-1
 */
int copyin(pagetable_t pagetable, char *dst, uint64 srcva, uint64 len)
{
    uint64 n, va0, pa0;
    pte_t *pte;
    
    // 检查地址有效性
    if (check_user_addr(pagetable, srcva, len) < 0)
        return -1;
    
    while (len > 0) {
        va0 = PGROUNDDOWN(srcva);
        
        // 查找页表项
        pte = walk_lookup(pagetable, va0);
        if (pte == 0 || (*pte & PTE_V) == 0 || (*pte & PTE_U) == 0) {
            return -1;  // 页面无效或不可访问
        }
        
        pa0 = PTE2PA(*pte);
        
        // 计算本次复制的字节数
        n = PGSIZE - (srcva - va0);
        if (n > len)
            n = len;
        
        // 复制数据
        memmove(dst, (void *)(pa0 + (srcva - va0)), n);
        
        len -= n;
        dst += n;
        srcva = va0 + PGSIZE;
    }
    
    return 0;
}

/**
 * 从用户空间复制字符串到内核空间（带长度限制）
 * @param pagetable: 用户页表
 * @param dst: 目标内核缓冲区
 * @param srcva: 源用户虚拟地址
 * @param max: 最大长度（包括\0）
 * @return: 成功返回0，失败返回-1
 */
int copyinstr(pagetable_t pagetable, char *dst, uint64 srcva, uint64 max)
{
    uint64 n, va0, pa0;
    int got_null = 0;
    pte_t *pte;
    
    while (got_null == 0 && max > 0) {
        va0 = PGROUNDDOWN(srcva);
        
        // 检查地址是否在用户空间
        if (va0 >= (1L << (VA_BITS - 1)))
            return -1;
        
        // 查找页表项
        pte = walk_lookup(pagetable, va0);
        if (pte == 0 || (*pte & PTE_V) == 0 || (*pte & PTE_U) == 0) {
            return -1;  // 页面无效
        }
        
        pa0 = PTE2PA(*pte);
        
        // 计算本次可以复制的最大字节数
        n = PGSIZE - (srcva - va0);
        if (n > max)
            n = max;
        
        // 逐字节复制，直到遇到'\0'或达到限制
        char *p = (char *)(pa0 + (srcva - va0));
        while (n > 0) {
            *dst = *p;
            if (*dst == '\0') {
                got_null = 1;
                break;
            }
            n--;
            max--;
            dst++;
            p++;
        }
        
        srcva = va0 + PGSIZE;
    }
    
    if (got_null) {
        return 0;
    } else {
        return -1;  // 字符串太长或没有终止符
    }
}

// 系统调用函数指针数组
static int (*syscalls[])(void) = {
    [SYS_fork]    sys_fork,
    [SYS_exit]    sys_exit,
    [SYS_wait]    sys_wait,
    [SYS_pipe]    0,  // 暂未实现
    [SYS_read]    sys_read,
    [SYS_kill]    sys_kill,
    [SYS_exec]    0,  // 暂未实现
    [SYS_fstat]   0,  // 暂未实现
    [SYS_chdir]   0,  // 暂未实现
    [SYS_dup]     0,  // 暂未实现
    [SYS_getpid]  sys_getpid,
    [SYS_sbrk]    sys_sbrk,
    [SYS_sleep]   sys_sleep,
    [SYS_uptime]  sys_uptime,
    [SYS_open]    sys_open,
    [SYS_write]   sys_write,
    [SYS_mknod]   0,  // 暂未实现
    [SYS_unlink]  sys_unlink,
    [SYS_link]    0,  // 暂未实现
    [SYS_mkdir]   sys_mkdir,
    [SYS_close]   sys_close,
};

// 系统调用名称数组（用于调试）
static char *syscall_names[] = {
    [SYS_fork]    "fork",
    [SYS_exit]    "exit",
    [SYS_wait]    "wait",
    [SYS_pipe]    "pipe",
    [SYS_read]    "read",
    [SYS_kill]    "kill",
    [SYS_exec]    "exec",
    [SYS_fstat]   "fstat",
    [SYS_chdir]   "chdir",
    [SYS_dup]     "dup",
    [SYS_getpid]  "getpid",
    [SYS_sbrk]    "sbrk",
    [SYS_sleep]   "sleep",
    [SYS_uptime]  "uptime",
    [SYS_open]    "open",
    [SYS_write]   "write",
    [SYS_mknod]   "mknod",
    [SYS_unlink]  "unlink",
    [SYS_link]    "link",
    [SYS_mkdir]   "mkdir",
    [SYS_close]   "close",
};

/**
 * 系统调用分发器
 * 从trapframe中获取系统调用号，调用相应的处理函数
 */
void syscall(void)
{
    int num;
    struct proc *p = myproc();
    
    if (p == 0 || p->trapframe == 0) {
        cprintf("[SYSCALL] ERROR: No current process or trapframe\n");
        return;
    }
    
    // 系统调用号存放在a7寄存器中
    num = p->trapframe->a7;
    
    const char *name = (num > 0 && num < sizeof(syscall_names)/sizeof(syscall_names[0]) && syscall_names[num]) 
                      ? syscall_names[num] : "unknown";
    
    cprintf("[SYSCALL] Dispatching syscall #%d (%s) for PID=%d\n", num, name, p->pid);
    
    // 检查系统调用号是否有效
    if (num > 0 && num < sizeof(syscalls)/sizeof(syscalls[0]) && syscalls[num]) {
        // 调用系统调用处理函数，返回值存放在a0寄存器
        p->trapframe->a0 = syscalls[num]();
        
        cprintf("[SYSCALL] Syscall %s returned %d\n", name, (int)p->trapframe->a0);
    } else {
        // 无效的系统调用号
        cprintf("[SYSCALL] PID %d: unknown syscall %d\n", p->pid, num);
        p->trapframe->a0 = -1;  // 返回错误
    }
}
