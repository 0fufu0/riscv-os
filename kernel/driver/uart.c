/*═══════════════════════════════════════════════════════════════════════════
 * UART驱动 - NS16550A兼容串口控制器
 * 【验收指导】实验一核心代码 - 最底层硬件输出
 *═══════════════════════════════════════════════════════════════════════════
 * 
 * 【硬件说明】
 *   - QEMU virt机器模拟NS16550A UART控制器
 *   - 基地址: 0x10000000 (MMIO映射)
 *   - 波特率: 115200 bps
 *   - 数据格式: 8N1 (8位数据，无校验，1位停止)
 * 
 * 【寄存器映射】
 *   偏移0: THR(发送) / RHR(接收)
 *   偏移1: IER (中断使能)
 *   偏移2: FCR(FIFO控制) / ISR(中断状态)
 *   偏移3: LCR (线路控制)
 *   偏移5: LSR (线路状态) - 用于检测收发就绪
 * 
 * 【验收时向老师展示】
 *   1. uart_init()如何配置UART硬件
 *   2. uart_putc()如何通过MMIO发送字符
 *   3. LSR寄存器检查发送器就绪状态
 * 
 * 【下一步】查看 kernel/lib/printf.c 了解如何基于uart构建printf
 *═══════════════════════════════════════════════════════════════════════════
 */

#include "types.h"

// QEMU virt 机器的UART地址
#define UART_BASE 0x10000000
#define UART_REG(reg) ((volatile uint8*)(UART_BASE + reg))

// UART寄存器偏移
#define UART_RHR 0  // 接收保持寄存器
#define UART_THR 0  // 发送保持寄存器
#define UART_IER 1  // 中断使能寄存器
#define UART_FCR 2  // FIFO控制寄存器
#define UART_ISR 2  // 中断状态寄存器
#define UART_LCR 3  // 线控制寄存器
#define UART_MCR 4  // 调制解调器控制寄存器
#define UART_LSR 5  // 线状态寄存器
#define UART_MSR 6  // 调制解调器状态寄存器
#define UART_SPR 7  // 暂存寄存器

// LSR位定义
#define UART_LSR_RX_READY (1 << 0)   // 数据就绪
#define UART_LSR_TX_EMPTY (1 << 5)   // 发送器空
#define UART_LSR_TX_IDLE  (1 << 6)   // 发送器空闲

/*─────────────────────────────────────────────────────────────────────────
 * 【验收关键点1】UART初始化流程
 * 
 * 配置步骤:
 *   1. 禁用中断 (IER = 0)
 *   2. 启用DLAB设置波特率分频器
 *   3. 配置8N1数据格式
 *   4. 启用FIFO缓冲
 *   5. 启用接收中断
 * 
 * 向老师说明:
 *   - DLAB位允许访问波特率分频器
 *   - 分频值0x0001对应115200波特率
 *   - LCR=0x03表示8位数据无校验
 *─────────────────────────────────────────────────────────────────────────
 */
// 初始化UART
void uart_init(void) {
    // 禁用中断
    *UART_REG(UART_IER) = 0x00;
    
    // 设置波特率 (115200)
    *UART_REG(UART_LCR) = 0x80;  // 启用DLAB
    *UART_REG(UART_THR) = 0x01;  // 分频低字节
    *UART_REG(UART_IER) = 0x00;  // 分频高字节
    
    // 8N1格式，禁用DLAB
    *UART_REG(UART_LCR) = 0x03;
    
    // 启用FIFO，清除它们，设置14字节阈值
    *UART_REG(UART_FCR) = 0xC7;
    
    // 启用中断
    *UART_REG(UART_IER) = 0x01;
}

// 检查是否可以发送字符
static int uart_can_send(void) {
    return *UART_REG(UART_LSR) & UART_LSR_TX_IDLE;
}

/*─────────────────────────────────────────────────────────────────────────
 * 【验收关键点2】字符发送机制
 * 
 * 发送流程:
 *   1. 检查LSR寄存器的TX_IDLE位
 *   2. 等待发送器空闲(忙等待)
 *   3. 写入THR寄存器发送字符
 *   4. 处理换行符自动添加回车
 * 
 * 向老师说明:
 *   - LSR第6位表示发送器完全空闲
 *   - 直接写MMIO地址即可发送
 *   - 这是所有输出的最底层实现
 *─────────────────────────────────────────────────────────────────────────
 */
// 等待并发送一个字符
void uart_putc(char c) {
    // 等待发送器就绪
    while (!uart_can_send()) {
        // 忙等待
    }
    
    // 发送字符
    *UART_REG(UART_THR) = c;
    
    // 如果是换行，还需要发送回车
    if (c == '\n') {
        uart_putc('\r');
    }
}

// 批量发送字符串
void uart_puts(const char *str) {
    while (*str) {
        uart_putc(*str++);
    }
}

// 检查是否有数据可读
int uart_can_recv(void) {
    return *UART_REG(UART_LSR) & UART_LSR_RX_READY;
}

// 读取一个字符
char uart_getc(void) {
    while (!uart_can_recv()) {
        // 忙等待
    }
    return *UART_REG(UART_RHR);
}
/*
#define UART_BASE 0x10000000
#define LSR_THRE (1 << 5)   // 发送保持寄存器空标志

void uart_putc(char c) {
    volatile char *lsr = (volatile char *)(UART_BASE + 5);
    volatile char *thr = (volatile char *)UART_BASE;
    while ((*lsr & LSR_THRE) == 0); // 等待发送缓冲区空闲
    *thr = c;               // 写入字符
}*/

