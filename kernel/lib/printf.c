#include "types.h"
#include "stdarg.h"
#include "driver/console.h"
#include "lib/number.h"
void print_int(int num);
void print_uint(unsigned int num, int base, int uppercase);
void print_pointer(uintptr_t ptr);

// 简单的格式化输出实现
int vprintf(const char *fmt, va_list ap) {
    int chars_printed = 0;
    
    for (int i = 0; fmt[i]; i++) {
        if (fmt[i] == '%') {
            i++;  // 跳过 '%'
            
            // 处理长度修饰符：l（long）
            int is_long = 0;
            if (fmt[i] == 'l') {
                is_long = 1;
                i++;  // 跳过 'l'
            }

            switch (fmt[i]) {
                case 'd':
                case 'i': {
                    int num = va_arg(ap, int);
                    print_int(num);
                    break;
                }
                
                case 'u': {
                    unsigned int num = va_arg(ap, unsigned int);
                    print_uint(num, 10, 1);
                    break;
                }
                
                case 'x': {
                    unsigned long num;
                    if (is_long) {
                        num = va_arg(ap, unsigned long);
                    } else {
                        num = va_arg(ap, unsigned int);
                    }
                    print_uint(num, 16, 0);
                    break;
                }
                
                case 'X': {
                    unsigned long num;
                    if (is_long) {
                        num = va_arg(ap, unsigned long);
                    } else {
                        num = va_arg(ap, unsigned int);
                    }
                    print_uint(num, 16, 1);
                    break;
                }
                
                case 'o': {
                    unsigned int num = va_arg(ap, unsigned int);
                    print_uint(num, 8, 1);
                    break;
                }
                
                case 'c': {
                    char c = (char)va_arg(ap, int);
                    console_putc(c);
                    chars_printed++;
                    break;
                }
                
                case 's': {
                    char *str = va_arg(ap, char*);
                    if (!str) str = "(null)";
                    console_puts(str);
                    break;
                }
                
                case 'p': {
                    void *ptr = va_arg(ap, void*);
                    print_pointer((uintptr_t)ptr);
                    break;
                }
                
                case '%': {
                    console_putc('%');
                    chars_printed++;
                    break;
                }
                
                default: {
                    // 未知格式，原样输出
                    console_putc('%');
                    if (is_long) {  // 如果之前有 'l'，也要输出
                        console_putc('l');
                    }
                    console_putc(fmt[i]);
                    chars_printed += (is_long ? 3 : 2);
                    break;
                }
            }
        } else {
            console_putc(fmt[i]);
            chars_printed++;
        }
    }
    
    return chars_printed;
}

int printf(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    int result = vprintf(fmt, ap);
    va_end(ap);
    return result;
}
