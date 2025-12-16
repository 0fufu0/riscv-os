/**
 * sysmem.c - 内存管理相关系统调用实现
 * 
 * 实现以下系统调用：
 * - sbrk: 调整进程堆大小
 */

#include "types.h"
#include "param.h"
#include "proc.h"
#include "syscall.h"
#include "defs.h"
#include "lib/printf.h"
#include "mm/vm.h"
#include "arch/riscv/riscv.h"

/**
 * sys_sbrk - sbrk系统调用
 * 增加或减少进程的堆空间
 * 参数：a0 = n (要增加的字节数，可以为负数表示减少)
 * 返回：原来的堆顶地址，失败返回-1
 */
int sys_sbrk(void)
{
    int n;
    uint64 old_sz;
    struct proc *p = myproc();
    
    if (argint(0, &n) < 0)
        return -1;
    
    if (p == 0 || p->pagetable == 0)
        return -1;
    
    old_sz = p->sz;
    
    if (n > 0) {
        // 增加堆空间
        uint64 new_sz = growproc(n);
        if (new_sz == 0) {
            return -1;  // 分配失败
        }
    } else if (n < 0) {
        // 减少堆空间
        uint64 new_sz = growproc(n);
        if (new_sz == 0) {
            return -1;  // 缩减失败
        }
    }
    
    return (int)old_sz;
}
