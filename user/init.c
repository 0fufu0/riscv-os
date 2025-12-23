#include "user.h"

// 初始化程序 - 系统启动后的第一个用户进程
int main(int argc, char *argv[]) {
    int pid, wpid;

    // 打开标准输入输出
    if(open("console", O_RDWR) < 0) {
        printf("init: cannot open console\n");
        exit(1);
    }
    dup(0);  // stdout
    dup(0);  // stderr

    printf("init: starting\n");

    while(1) {
        printf("init: starting sh\n");
        pid = fork();
        if(pid < 0) {
            printf("init: fork failed\n");
            exit(1);
        }
        if(pid == 0) {
            // 子进程 - 执行shell
            exec("sh", argv);
            printf("init: exec sh failed\n");
            exit(1);
        }

        // 父进程 - 等待shell退出
        while(1) {
            wpid = wait(0);
            if(wpid == pid) {
                // shell退出了，重新启动
                break;
            } else if(wpid < 0) {
                printf("init: wait returned error\n");
                break;
            }
        }
    }

    return 0;
}
