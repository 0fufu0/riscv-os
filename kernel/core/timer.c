/**
 * timer.c - 时钟中断管理
 * 
 * 实现基于SBI的时钟中断管理
 */

#include "types.h"
#include "param.h"
#include "arch/riscv/riscv.h"
#include "lib/printf.h"

// 外部声明
extern void sbi_set_timer(uint64 stime_value);

// 时钟频率（QEMU默认10MHz）
#define TIMER_FREQ 10000000
// 时钟中断间隔（10ms = 100Hz）
#define TIMER_INTERVAL (TIMER_FREQ / 100)

// 调试宏
#define TIMER_DEBUG 0

#if TIMER_DEBUG
#define timer_debug(fmt, ...) cprintf("[TIMER] " fmt, ##__VA_ARGS__)
#else
#define timer_debug(fmt, ...) do {} while(0)
#endif

// 全局变量
static uint64 timer_interval = TIMER_INTERVAL;
static volatile uint64 system_ticks = 0;

/**
 * 时钟中断初始化
 */
void timer_init(void)
{
    cprintf("[TIMER] Initializing timer system...\n");
    cprintf("  - Timer frequency: %d Hz\n", TIMER_FREQ);
    cprintf("  - Interrupt interval: %lu cycles (~%d ms)\n", 
            timer_interval, 1000 / 100);
    
    // 设置第一次时钟中断
    uint64 next_timer = r_time() + timer_interval;
    sbi_set_timer(next_timer);
    
    timer_debug("First timer set to: %lu\n", next_timer);
    
    cprintf("[TIMER] Timer initialized\n");
}

/**
 * 时钟中断处理函数
 */
void timer_handler(void)
{
    // 增加系统tick计数
    system_ticks++;
    
    // 设置下一次时钟中断
    uint64 next_timer = r_time() + timer_interval;
    sbi_set_timer(next_timer);
    
    // 每100次打印一次（约1秒）
    if (system_ticks % 100 == 0) {
        timer_debug("Timer tick: %lu (time=%lu)\n", system_ticks, r_time());
    }
}

/**
 * 获取系统tick数
 */
uint64 get_ticks(void)
{
    return system_ticks;
}

/**
 * 获取当前时间（周期数）
 */
uint64 get_time_cycles(void)
{
    return r_time();
}

/**
 * 简单延时函数（基于tick）
 * @param ticks: 延时的tick数
 */
void delay_ticks(uint64 ticks)
{
    uint64 start = system_ticks;
    while (system_ticks - start < ticks) {
        // 忙等待
    }
}

/**
 * 简单延时函数（毫秒）
 * @param ms: 延时的毫秒数
 */
void delay_ms(uint64 ms)
{
    // 100 ticks = 1秒 = 1000ms
    // 所以 1ms = 0.1 ticks
    uint64 ticks = (ms * 100) / 1000;
    if (ticks == 0) ticks = 1;
    delay_ticks(ticks);
}

/**
 * 设置时钟中断间隔
 * @param interval_cycles: 间隔周期数
 */
void timer_set_interval(uint64 interval_cycles)
{
    timer_interval = interval_cycles;
    cprintf("[TIMER] Timer interval set to %lu cycles\n", interval_cycles);
}
