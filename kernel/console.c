#include "types.h"
#include "uart.h"

// 简单的控制台输出
void console_putc(char c) {
    uart_putc(c);
}

void console_puts(const char *s) {
    uart_puts(s);
}

void console_write(const char *buf, int n) {
    for (int i = 0; i < n; i++) {
        console_putc(buf[i]);
    }
}

// 读取一行输入（简单的行编辑）
void console_readline(char *buf, int max_len) {
    int pos = 0;
    char c;
    
    while (1) {
        c = uart_getc();
        
        // 回车键结束输入
        if (c == '\r' || c == '\n') {
            console_putc('\n');
            buf[pos] = '\0';
            return;
        }
        
        // 退格键处理
        if (c == '\b' || c == 127) {
            if (pos > 0) {
                pos--;
                console_puts("\b \b");  // 回退、空格、再回退
            }
            continue;
        }
        
        // 普通字符
        if (pos < max_len - 1 && c >= 32 && c <= 126) {
            buf[pos++] = c;
            console_putc(c);
        }
    }
}
