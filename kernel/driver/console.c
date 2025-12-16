#include "types.h"
#include "driver/uart.h"
#include "defs.h"
#include "param.h"
#include <stdarg.h> 

// ==================== 辅助函数定义 ====================

// 打印单个字符
static void print_char(char c) {
    uart_putc(c);
}

// 打印字符串
static void print_string(const char *s) {
    while (*s) {
        print_char(*s++);
    }
}

// 打印数字（十进制）
static void print_int(int num) {
    char buf[12];  // 足够存储int的最大值（包括符号）
    int i = 0;
    int is_negative = 0;
    
    // 处理负数
    if (num < 0) {
        is_negative = 1;
        num = -num;
    }
    
    // 处理0的特殊情况
    if (num == 0) {
        buf[i++] = '0';
    } else {
        // 提取数字位
        while (num > 0) {
            buf[i++] = '0' + (num % 10);
            num /= 10;
        }
    }
    
    // 添加负号
    if (is_negative) {
        buf[i++] = '-';
    }
    
    // 反转字符串并打印
    while (i > 0) {
        print_char(buf[--i]);
    }
}

// 打印无符号整数（十进制）
static void print_uint(unsigned int num) {
    char buf[11];  // 足够存储32位无符号整数
    int i = 0;
    
    if (num == 0) {
        buf[i++] = '0';
    } else {
        while (num > 0) {
            buf[i++] = '0' + (num % 10);
            num /= 10;
        }
    }
    
    // 反转字符串并打印
    while (i > 0) {
        print_char(buf[--i]);
    }
}

// 打印十六进制数
static void print_hex(uint64 num, int uppercase) {
    const char *digits = uppercase ? "0123456789ABCDEF" : "0123456789abcdef";
    char buf[17];  // 64位十六进制最多16个字符
    int i = 0;
    
    if (num == 0) {
        buf[i++] = '0';
    } else {
        while (num > 0) {
            buf[i++] = digits[num & 0xF];
            num >>= 4;
        }
    }
    
    // 反转字符串并打印
    while (i > 0) {
        print_char(buf[--i]);
    }
}

// 打印指针
static void print_pointer(void *ptr) {
    print_string("0x");
    print_hex((uint64)ptr, 0);  // 指针通常用小写十六进制
}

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

// 控制台输出（带颜色支持）
void cprintf(const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    
    while (*fmt) {
        if (*fmt != '%') {
            // 普通字符，直接输出
            print_char(*fmt);
            fmt++;
            continue;
        }
        
        // 遇到%，处理格式说明符
        fmt++;  // 跳过%
        
        // 检查格式修饰符
        int long_flag = 0;
        
        // 处理长修饰符
        if (*fmt == 'l') {
            long_flag = 1;
            fmt++;
        }
        
        // 处理格式字符
        switch (*fmt) {
            case 'c': {
                // 字符
                char c = (char)va_arg(args, int);
                print_char(c);
                break;
            }
            
            case 's': {
                // 字符串
                char *s = va_arg(args, char*);
                if (s == NULL) {
                    print_string("(null)");
                } else {
                    print_string(s);
                }
                break;
            }
            
            case 'd': {
                // 十进制整数
                if (long_flag) {
                    long num = va_arg(args, long);
                    // 简化处理，长整型也使用普通整数打印
                    // 实际应该实现print_long函数
                    print_int((int)num);
                } else {
                    int num = va_arg(args, int);
                    print_int(num);
                }
                break;
            }
            case 'l': {
                // 可能是%ld或%lx
                fmt++;
                if (*fmt == 'd') {
                    // 64位十进制整数
                    long num = va_arg(args, long);
                    if (num < 0) {
                        print_char('-');
                        num = -num;
                    }
                    print_int((uint64)num);
                } else if (*fmt == 'u') {
                    // 64位无符号十进制整数
                    unsigned long num = va_arg(args, unsigned long);
                    print_int(num);
                } else if (*fmt == 'x') {
                    // 64位十六进制整数（小写）
                    unsigned long num = va_arg(args, unsigned long);
                    print_hex(num, 0);
                } else if (*fmt == 'X') {
                    // 64位十六进制整数（大写）
                    unsigned long num = va_arg(args, unsigned long);
                    print_hex(num, 1);
                } else {
                    // 未知格式，原样输出
                    print_char('%');
                    print_char('l');
                    print_char(*fmt);
                }
                break;
            }
            
            case 'u': {
                // 无符号十进制整数
                if (long_flag) {
                    unsigned long num = va_arg(args, unsigned long);
                    // 简化处理
                    print_uint((unsigned int)num);
                } else {
                    unsigned int num = va_arg(args, unsigned int);
                    print_uint(num);
                }
                break;
            }
            
            
            case 'x': {
                // 十六进制整数（小写）
                if (long_flag) {
                    unsigned long num = va_arg(args, unsigned long);
                    print_hex(num, 0);
                } else {
                    unsigned int num = va_arg(args, unsigned int);
                    print_hex(num, 0);
                }
                break;
            }
            
            case 'X': {
                // 十六进制整数（大写）
                if (long_flag) {
                    unsigned long num = va_arg(args, unsigned long);
                    print_hex(num, 1);
                } else {
                    unsigned int num = va_arg(args, unsigned int);
                    print_hex(num, 1);
                }
                break;
            }
            
            case 'p': {
                // 指针
                void *ptr = va_arg(args, void*);
                print_pointer(ptr);
                break;
            }
            
            case '%': {
                // 百分号本身
                print_char('%');
                break;
            }
            
            default: {
                // 未知格式说明符，原样输出
                print_char('%');
                print_char(*fmt);
                break;
            }
        }
        
        fmt++;  // 处理下一个字符
    }
    
    va_end(args);
}

// 内核恐慌处理
void panic(const char* s) {
    cprintf("kernel panic: %s\n", s);
    
    // 禁用中断并进入无限循环
    asm volatile("csrc sstatus, %0" : : "r"(0x8)); // 清除SIE位
    for(;;) {
        asm volatile("wfi"); // 等待中断
    }
}