#ifndef _USER_H_
#define _USER_H_

// stat结构（前置声明，以便系统调用使用）
struct stat {
    int dev;     // 文件系统的磁盘设备号
    unsigned int ino;    // inode号
    short type;  // 文件类型
    short nlink; // 硬链接数
    unsigned long size; // 文件字节数
};

// 系统调用声明
int fork(void);
int exit(int status) __attribute__((noreturn));
int wait(int *status);
int pipe(int*);
int write(int fd, const void *buf, int n);
int read(int fd, void *buf, int n);
int close(int fd);
int kill(int pid);
int exec(const char *path, char *const argv[]);
int open(const char *path, int flags);
int mknod(const char *path, short major, short minor);
int unlink(const char *path);
int fstat(int fd, struct stat *st);
int link(const char *old, const char *new);
int mkdir(const char *path);
int chdir(const char *path);
int dup(int fd);
int getpid(void);
char* sbrk(int n);
int sleep(int ticks);
int uptime(void);

// 库函数声明
int stat(const char *path, struct stat *st);
char* strcpy(char *dst, const char *src);
void *memmove(void *dst, const void *src, int n);
char* strchr(const char *s, char c);
int strcmp(const char *p, const char *q);
void fprintf(int fd, const char *fmt, ...);
void printf(const char *fmt, ...);
char* gets(char *buf, int max);
int strlen(const char *s);
void* memset(void *dst, int c, unsigned int n);
void* malloc(unsigned int n);
void free(void *p);
int atoi(const char *s);
int memcmp(const void *s1, const void *s2, unsigned int n);
void *memcpy(void *dst, const void *src, unsigned int n);

// 文件类型
#define T_DIR     1   // 目录
#define T_FILE    2   // 文件
#define T_DEVICE  3   // 设备

// 文件打开标志
#define O_RDONLY  0x000
#define O_WRONLY  0x001
#define O_RDWR    0x002
#define O_CREATE  0x200
#define O_TRUNC   0x400

#endif // _USER_H_
