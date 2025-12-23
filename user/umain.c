#include "user.h"

// 用户程序入口点
// 在C runtime启动后，_start会调用main函数
extern int main(int argc, char *argv[]);

// 用户程序起始汇编代码会跳转到这里
void _start(int argc, char *argv[]) {
    int ret = main(argc, argv);
    exit(ret);
}

// 如果main返回了，这是一个备用出口
__attribute__((noreturn))
void _exit_fallback(void) {
    exit(0);
    while(1);  // 永远不应该到达这里
}
