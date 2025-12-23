#include "user.h"

static char digits[] = "0123456789ABCDEF";

// 输出整数
static void printint(int fd, int xx, int base, int sgn) {
    char buf[16];
    int i, neg;
    unsigned int x;

    neg = 0;
    if(sgn && xx < 0) {
        neg = 1;
        x = -xx;
    } else {
        x = xx;
    }

    i = 0;
    do {
        buf[i++] = digits[x % base];
    } while((x /= base) != 0);

    if(neg)
        buf[i++] = '-';

    while(--i >= 0)
        write(fd, buf + i, 1);
}

// 输出指针
static void printptr(int fd, unsigned long x) {
    int i;
    write(fd, "0x", 2);
    for (i = 0; i < (sizeof(unsigned long) * 2); i++, x <<= 4)
        write(fd, &digits[x >> (sizeof(unsigned long) * 8 - 4)], 1);
}

// 可变参数printf实现
void vprintf(int fd, const char *fmt, __builtin_va_list ap) {
    char *s;
    int c, i, state;

    state = 0;
    for(i = 0; fmt[i]; i++) {
        c = fmt[i] & 0xff;
        if(state == 0) {
            if(c == '%') {
                state = '%';
            } else {
                write(fd, &c, 1);
            }
        } else if(state == '%') {
            if(c == 'd') {
                printint(fd, __builtin_va_arg(ap, int), 10, 1);
            } else if(c == 'l') {
                printint(fd, __builtin_va_arg(ap, long), 10, 0);
            } else if(c == 'x') {
                printint(fd, __builtin_va_arg(ap, int), 16, 0);
            } else if(c == 'p') {
                printptr(fd, __builtin_va_arg(ap, unsigned long));
            } else if(c == 's') {
                s = __builtin_va_arg(ap, char*);
                if(s == 0)
                    s = "(null)";
                while(*s != 0) {
                    write(fd, s, 1);
                    s++;
                }
            } else if(c == 'c') {
                c = __builtin_va_arg(ap, int);
                write(fd, &c, 1);
            } else if(c == '%') {
                write(fd, &c, 1);
            } else {
                // 未知格式，输出 %c
                write(fd, "%", 1);
                write(fd, &c, 1);
            }
            state = 0;
        }
    }
}

// fprintf实现
void fprintf(int fd, const char *fmt, ...) {
    __builtin_va_list ap;
    __builtin_va_start(ap, fmt);
    vprintf(fd, fmt, ap);
    __builtin_va_end(ap);
}

// printf实现 (输出到标准输出fd=1)
void printf(const char *fmt, ...) {
    __builtin_va_list ap;
    __builtin_va_start(ap, fmt);
    vprintf(1, fmt, ap);
    __builtin_va_end(ap);
}
