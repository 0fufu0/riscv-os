/**
 * sbi.c - SBI (Supervisor Binary Interface) 接口
 * 
 * SBI是机器模式软件提供给监督模式的接口
 * 主要用于：时钟中断、IPI、远程fence等
 */

#include "types.h"

// SBI调用号定义
#define SBI_SET_TIMER 0
#define SBI_CONSOLE_PUTCHAR 1
#define SBI_CONSOLE_GETCHAR 2
#define SBI_CLEAR_IPI 3
#define SBI_SEND_IPI 4
#define SBI_REMOTE_FENCE_I 5
#define SBI_REMOTE_SFENCE_VMA 6
#define SBI_REMOTE_SFENCE_VMA_ASID 7
#define SBI_SHUTDOWN 8

// SBI扩展ID（SBI规范0.2+）
#define SBI_EXT_BASE 0x10
#define SBI_EXT_TIME 0x54494D45
#define SBI_EXT_IPI 0x735049
#define SBI_EXT_RFENCE 0x52464E43
#define SBI_EXT_HSM 0x48534D
#define SBI_EXT_SRST 0x53525354

/**
 * SBI调用封装
 * 使用ecall指令陷入机器模式
 */
static inline long
sbi_call(long ext, long fid, long arg0, long arg1, long arg2)
{
    register long a0 asm("a0") = arg0;
    register long a1 asm("a1") = arg1;
    register long a2 asm("a2") = arg2;
    register long a6 asm("a6") = fid;
    register long a7 asm("a7") = ext;
    
    asm volatile (
        "ecall"
        : "+r"(a0)
        : "r"(a1), "r"(a2), "r"(a6), "r"(a7)
        : "memory"
    );
    
    return a0;
}

/**
 * 设置时钟中断
 * @param stime_value: 下次时钟中断的时间值
 */
void sbi_set_timer(uint64 stime_value)
{
    sbi_call(SBI_EXT_TIME, 0, stime_value, 0, 0);
}

/**
 * 控制台输出单个字符
 */
void sbi_console_putchar(int ch)
{
    sbi_call(SBI_EXT_BASE, SBI_CONSOLE_PUTCHAR, ch, 0, 0);
}

/**
 * 控制台获取单个字符
 */
int sbi_console_getchar(void)
{
    return sbi_call(SBI_EXT_BASE, SBI_CONSOLE_GETCHAR, 0, 0, 0);
}

/**
 * 系统关机
 */
void sbi_shutdown(void)
{
    sbi_call(SBI_EXT_SRST, 0, 0, 0, 0);
}
