#include "user.h"

// hello - 简单的测试程序
int main(int argc, char *argv[]) {
    printf("Hello from user space!\n");
    printf("This is a user-mode program running in RISC-V OS.\n");
    printf("Process ID: %d\n", getpid());
    printf("System uptime: %d ticks\n", uptime());
    
    return 0;
}
