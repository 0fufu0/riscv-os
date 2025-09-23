extern void uart_puts(char *s);

void hello_world() {
    uart_puts("Hello, Minimal OS!\n");
}

void start() {
    // 硬件初始化（此处仅需串口）
    // 跳转至用户程序前执行
    hello_world();
    while (1) {} // 死循环防止重启
}
