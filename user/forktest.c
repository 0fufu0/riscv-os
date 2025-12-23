#include "user.h"

// forktest - 测试fork功能
int main(int argc, char *argv[]) {
    int pid;
    
    printf("forktest: starting\n");
    
    pid = fork();
    if(pid < 0) {
        printf("forktest: fork failed\n");
        exit(1);
    }
    
    if(pid == 0) {
        // 子进程
        printf("forktest: child process, pid=%d\n", getpid());
        printf("forktest: child sleeping...\n");
        sleep(10);
        printf("forktest: child exiting\n");
        exit(0);
    } else {
        // 父进程
        printf("forktest: parent process, pid=%d, child=%d\n", getpid(), pid);
        printf("forktest: parent waiting for child...\n");
        int status;
        int wpid = wait(&status);
        printf("forktest: child %d exited with status %d\n", wpid, status);
    }
    
    printf("forktest: done\n");
    return 0;
}
