#define UART_BASE 0x10000000
#define LSR_THRE (1 << 5)   // 发送保持寄存器空标志

void uart_putc(char c) {
    volatile char *lsr = (volatile char *)(UART_BASE + 5);
    volatile char *thr = (volatile char *)UART_BASE;
    while ((*lsr & LSR_THRE) == 0); // 等待发送缓冲区空闲
    *thr = c;               // 写入字符
}

void uart_puts(char *s) {
    while (*s) {
        uart_putc(*s++);    // 逐字符输出
    }
}
