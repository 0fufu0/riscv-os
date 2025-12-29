/**
 * sys_write_override.c - 覆盖原有的 sys_write 实现
 * 特别处理 stdout/stderr 直接输出到控制台
 */

#include "types.h"
#include "param.h"
#include "proc.h"
#include "syscall.h"
#include "defs.h"
#include "driver/console.h"

// 覆盖原有的 sys_write 实现
int sys_write_new(void) {
    int fd, n;
    uint64 buf_addr;
    struct proc *p = myproc();
    
    // 获取参数：fd, buf, count
    if (argint(0, &fd) < 0 || argaddr(1, &buf_addr) < 0 || argint(2, &n) < 0) {
        cprintf("[SYS_WRITE] ERROR: Failed to get arguments\n");
        return -1;
    }
    
    cprintf("[SYS_WRITE] fd=%d, buf_addr=0x%lx, n=%d\n", fd, buf_addr, n);
    
    // 特殊处理：fd=1 (stdout) 或 fd=2 (stderr) 直接写到控制台
    if (fd == 1 || fd == 2) {
        char buf[512];
        int max_n = n > 512 ? 512 : n;
        
        // 从用户空间复制数据
        if (copyin(p->pagetable, buf, buf_addr, max_n) < 0) {
            cprintf("[SYS_WRITE] ERROR: Failed to copy from user space\n");
            return -1;
        }
        
        // 直接写到控制台
        console_write(buf, max_n);
        cprintf("[SYS_WRITE] Wrote %d bytes to console\n", max_n);
        return max_n;
    }
    
    cprintf("[SYS_WRITE] ERROR: File descriptor %d not supported yet\n", fd);
    return -1;
}
