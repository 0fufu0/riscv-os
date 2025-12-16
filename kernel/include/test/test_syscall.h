#ifndef _TEST_SYSCALL_H_
#define _TEST_SYSCALL_H_

// 系统调用测试函数
void test_syscall_system(void);
void test_syscall_getpid(void);
void test_syscall_argint(void);
void test_syscall_argaddr(void);
void test_syscall_copy(void);
void test_syscall_dispatcher(void);
void test_syscall_invalid(void);
void test_syscall_uptime(void);

#endif // _TEST_SYSCALL_H_
