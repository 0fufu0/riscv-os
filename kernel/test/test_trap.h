/**
 * test_trap.h - 中断和异常测试头文件
 */

#ifndef _TEST_TRAP_H_
#define _TEST_TRAP_H_

// 测试函数声明
void test_trap_system(void);

// 中断处理函数类型
typedef void (*interrupt_handler_t)(void);

#endif // _TEST_TRAP_H_
