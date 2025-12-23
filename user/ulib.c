#include "user.h"

// 字符串复制
char* strcpy(char *s, const char *t) {
    char *os = s;
    while((*s++ = *t++) != 0)
        ;
    return os;
}

// 字符串比较
int strcmp(const char *p, const char *q) {
    while(*p && *p == *q)
        p++, q++;
    return (unsigned char)*p - (unsigned char)*q;
}

// 字符串长度
int strlen(const char *s) {
    int n;
    for(n = 0; s[n]; n++)
        ;
    return n;
}

// 内存设置
void* memset(void *dst, int c, unsigned int n) {
    char *cdst = (char *) dst;
    for(unsigned int i = 0; i < n; i++) {
        cdst[i] = c;
    }
    return dst;
}

// 查找字符
char* strchr(const char *s, char c) {
    for(; *s; s++)
        if(*s == c)
            return (char*)s;
    return 0;
}

// 从文件描述符读取一行
char* gets(char *buf, int max) {
    int i, cc;
    char c;

    for(i = 0; i + 1 < max; ) {
        cc = read(0, &c, 1);
        if(cc < 1)
            break;
        buf[i++] = c;
        if(c == '\n' || c == '\r')
            break;
    }
    buf[i] = '\0';
    return buf;
}

// 获取文件状态
int stat(const char *n, struct stat *st) {
    int fd;
    int r;

    fd = open(n, O_RDONLY);
    if(fd < 0)
        return -1;
    r = fstat(fd, st);
    close(fd);
    return r;
}

// 字符串转整数
int atoi(const char *s) {
    int n = 0;
    while('0' <= *s && *s <= '9')
        n = n * 10 + *s++ - '0';
    return n;
}

// 内存移动
void* memmove(void *vdst, const void *vsrc, int n) {
    char *dst = vdst;
    const char *src = vsrc;
    if(src > dst) {
        while(n-- > 0)
            *dst++ = *src++;
    } else {
        dst += n;
        src += n;
        while(n-- > 0)
            *--dst = *--src;
    }
    return vdst;
}

// 内存复制
void* memcpy(void *dst, const void *src, unsigned int n) {
    return memmove(dst, src, n);
}

// 内存比较
int memcmp(const void *s1, const void *s2, unsigned int n) {
    const char *p1 = s1, *p2 = s2;
    while(n-- > 0) {
        if(*p1 != *p2) {
            return *p1 - *p2;
        }
        p1++;
        p2++;
    }
    return 0;
}
