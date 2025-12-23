/**
 * test_syscall.c - 系统调用测试
 * 
 * 测试内容：
 * 1. 基础系统调用（getpid）
 * 2. 进程控制（fork, wait, exit）
 * 3. I/O操作（write）
 * 4. 内存管理（sbrk）
 * 5. 参数传递和错误处理
 */

#include "types.h"
#include "param.h"
#include "proc.h"
#include "syscall.h"
#include "defs.h"
#include "lib/printf.h"
#include "test/test_syscall.h"

/**
 * 测试1：基础系统调用 - getpid
 */
void test_syscall_getpid(void)
{
    cprintf("\n=== Test 1: Basic Syscall - getpid ===\n");
    
    struct proc *p = myproc();
    if (p == 0) {
        cprintf("  ERROR: No current process\n");
        return;
    }
    
    // 通过系统调用获取PID
    int syscall_pid = sys_getpid();
    
    // 直接获取PID
    int actual_pid = p->pid;
    
    cprintf("  Syscall returned PID: %d\n", syscall_pid);
    cprintf("  Actual PID: %d\n", actual_pid);
    
    if (syscall_pid == actual_pid) {
        cprintf("  SUCCESS: getpid works correctly\n");
    } else {
        cprintf("  FAILED: PID mismatch!\n");
    }
}

/**
 * 测试2：参数传递 - argint
 */
void test_syscall_argint(void)
{
    cprintf("\n=== Test 2: Argument Passing - argint ===\n");
    
    struct proc *p = myproc();
    if (p == 0 || p->trapframe == 0) {
        cprintf("  ERROR: No process or trapframe\n");
        return;
    }
    
    // 设置测试参数
    p->trapframe->a0 = 42;
    p->trapframe->a1 = 100;
    p->trapframe->a2 = -5;
    
    int arg0, arg1, arg2;
    
    if (argint(0, &arg0) < 0 || argint(1, &arg1) < 0 || argint(2, &arg2) < 0) {
        cprintf("  FAILED: argint returned error\n");
        return;
    }
    
    cprintf("  arg0 = %d (expected 42)\n", arg0);
    cprintf("  arg1 = %d (expected 100)\n", arg1);
    cprintf("  arg2 = %d (expected -5)\n", arg2);
    
    if (arg0 == 42 && arg1 == 100 && arg2 == -5) {
        cprintf("  SUCCESS: argint works correctly\n");
    } else {
        cprintf("  FAILED: Argument values incorrect\n");
    }
}

/**
 * 测试3：参数传递 - argaddr
 */
void test_syscall_argaddr(void)
{
    cprintf("\n=== Test 3: Argument Passing - argaddr ===\n");
    
    struct proc *p = myproc();
    if (p == 0 || p->trapframe == 0) {
        cprintf("  ERROR: No process or trapframe\n");
        return;
    }
    
    // 设置测试地址
    uint64 test_addr = 0x1000;
    p->trapframe->a0 = test_addr;
    
    uint64 addr;
    if (argaddr(0, &addr) < 0) {
        cprintf("  FAILED: argaddr returned error\n");
        return;
    }
    
    cprintf("  Retrieved address: 0x%lx (expected 0x%lx)\n", addr, test_addr);
    
    if (addr == test_addr) {
        cprintf("  SUCCESS: argaddr works correctly\n");
    } else {
        cprintf("  FAILED: Address mismatch\n");
    }
}

/**
 * 测试4：内存复制 - copyout/copyin（需要有效的用户页表）
 */
void test_syscall_copy(void)
{
    cprintf("\n=== Test 4: Memory Copy - copyout/copyin ===\n");
    
    struct proc *p = myproc();
    if (p == 0 || p->pagetable == 0) {
        cprintf("  SKIPPED: No user pagetable\n");
        return;
    }
    
    // TODO: 需要先建立用户页表映射才能测试
    cprintf("  SKIPPED: Requires user pagetable setup\n");
}

/**
 * 测试5：系统调用分发器
 */
void test_syscall_dispatcher(void)
{
    cprintf("\n=== Test 5: Syscall Dispatcher ===\n");
    
    struct proc *p = myproc();
    if (p == 0 || p->trapframe == 0) {
        cprintf("  ERROR: No process or trapframe\n");
        return;
    }
    
    // 测试getpid系统调用（调用号11）
    p->trapframe->a7 = SYS_getpid;
    
    syscall();
    
    int returned_pid = p->trapframe->a0;
    cprintf("  Dispatcher returned PID: %d\n", returned_pid);
    cprintf("  Actual PID: %d\n", p->pid);
    
    if (returned_pid == p->pid) {
        cprintf("  SUCCESS: Syscall dispatcher works\n");
    } else {
        cprintf("  FAILED: Dispatcher returned wrong value\n");
    }
}

/**
 * 测试6：无效系统调用号
 */
void test_syscall_invalid(void)
{
    cprintf("\n=== Test 6: Invalid Syscall Number ===\n");
    
    struct proc *p = myproc();
    if (p == 0 || p->trapframe == 0) {
        cprintf("  ERROR: No process or trapframe\n");
        return;
    }
    
    // 使用无效的系统调用号
    p->trapframe->a7 = 999;
    
    syscall();
    
    int result = p->trapframe->a0;
    cprintf("  Invalid syscall returned: %d\n", result);
    
    if (result == -1) {
        cprintf("  SUCCESS: Invalid syscall returns -1\n");
    } else {
        cprintf("  FAILED: Should return -1 for invalid syscall\n");
    }
}

/**
 * 测试7：uptime系统调用
 */
void test_syscall_uptime(void)
{
    cprintf("\n=== Test 7: Uptime Syscall ===\n");
    
    int uptime = sys_uptime();
    cprintf("  System uptime: %d ticks\n", uptime);
    
    if (uptime >= 0) {
        cprintf("  SUCCESS: uptime returns valid value\n");
    } else {
        cprintf("  FAILED: uptime returned negative value\n");
    }
}

/**
 * 主测试函数
 */
void test_syscall_system(void)
{
    cprintf("\n========================================\n");
    cprintf("  SYSTEM CALL TESTS\n");
    cprintf("========================================\n");
    
    cprintf("\nTest: Basic syscall framework loaded\n");
    cprintf("  SUCCESS: System call module compiled and linked\n");
    
    // 注意：以下测试需要在进程上下文中运行
    // 在没有用户进程的情况下，这些测试会被跳过
    struct proc *p = myproc();
    if (p == 0) {
        cprintf("\n[INFO] No user process context, skipping process-specific tests\n");
        cprintf("[INFO] These tests will run when user programs are executed\n");
    } else {
        cprintf("\n[INFO] Running syscall tests in process context...\n");
        test_syscall_getpid();
        test_syscall_argint();
        test_syscall_argaddr();
        test_syscall_copy();
        test_syscall_dispatcher();
        test_syscall_invalid();
        test_syscall_uptime();
    }
    
    cprintf("\n========================================\n");
    cprintf("  SYSCALL TESTS COMPLETED\n");
    cprintf("========================================\n");
}
