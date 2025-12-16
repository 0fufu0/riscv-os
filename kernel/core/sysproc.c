/**
 * sysproc.c - 进程相关系统调用实现
 * 
 * 实现以下系统调用：
 * - fork: 创建子进程
 * - exit: 终止进程
 * - wait: 等待子进程
 * - kill: 杀死进程
 * - getpid: 获取进程ID
 * - sleep: 睡眠指定时间
 * - uptime: 获取系统运行时间
 */

#include "types.h"
#include "param.h"
#include "proc.h"
#include "syscall.h"
#include "defs.h"
#include "lib/printf.h"
#include "arch/riscv/riscv.h"

extern uint64 timer_ticks;

/**
 * sys_fork - fork系统调用
 * 创建当前进程的副本
 * 返回：子进程返回0，父进程返回子进程PID，失败返回-1
 */
int sys_fork(void)
{
    return fork_process();
}

/**
 * sys_exit - exit系统调用
 * 终止当前进程
 * 参数：a0 = 退出状态码
 */
int sys_exit(void)
{
    int status;
    
    if (argint(0, &status) < 0)
        return -1;
    
    exit_process(status);
    
    return 0;  // 不会执行到这里
}

/**
 * sys_wait - wait系统调用
 * 等待任意子进程退出
 * 参数：a0 = 指向存放退出状态的指针（可为NULL）
 * 返回：子进程PID，失败返回-1
 */
int sys_wait(void)
{
    uint64 addr;
    int status;
    int pid;
    struct proc *p = myproc();
    
    if (argaddr(0, &addr) < 0)
        return -1;
    
    pid = wait_process(&status);
    
    // 如果指针非空，将退出状态复制到用户空间
    if (pid > 0 && addr != 0) {
        if (copyout(p->pagetable, addr, (char *)&status, sizeof(status)) < 0) {
            return -1;
        }
    }
    
    return pid;
}

/**
 * sys_kill - kill系统调用
 * 向指定进程发送终止信号
 * 参数：a0 = 目标进程PID
 * 返回：成功返回0，失败返回-1
 */
int sys_kill(void)
{
    int pid;
    
    if (argint(0, &pid) < 0)
        return -1;
    
    return kill_process(pid);
}

/**
 * sys_getpid - getpid系统调用
 * 获取当前进程的PID
 * 返回：当前进程的PID
 */
int sys_getpid(void)
{
    struct proc *p = myproc();
    
    if (p == 0)
        return -1;
    
    return p->pid;
}

/**
 * sys_sleep - sleep系统调用
 * 让进程睡眠指定的时钟tick数
 * 参数：a0 = 睡眠的tick数
 * 返回：成功返回0，失败返回-1
 */
int sys_sleep(void)
{
    int n;
    uint64 ticks0;
    struct proc *p = myproc();
    
    if (argint(0, &n) < 0)
        return -1;
    
    if (n <= 0)
        return 0;
    
    acquire(&p->lock);
    
    ticks0 = timer_ticks;
    
    while (timer_ticks - ticks0 < n) {
        if (p->killed) {
            release(&p->lock);
            return -1;
        }
        
        // 在timer_ticks上睡眠
        sleep(&timer_ticks, &p->lock);
    }
    
    release(&p->lock);
    
    return 0;
}

/**
 * sys_uptime - uptime系统调用
 * 获取系统启动以来的时钟tick数
 * 返回：系统运行的tick数
 */
int sys_uptime(void)
{
    return (int)timer_ticks;
}
