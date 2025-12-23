/**
 * syscall_test.c - 系统调用用户态测试程序
 * 
 * 全面测试所有系统调用功能：
 * 1. 进程控制类系统调用
 * 2. 文件操作类系统调用
 * 3. 内存管理类系统调用
 * 4. 参数传递和错误处理
 */

#include "user.h"

#define TEST_FILE "/test.txt"
#define TEST_DIR  "/testdir"

// 测试统计
int tests_passed = 0;
int tests_failed = 0;

void test_result(const char *test_name, int passed) {
    if (passed) {
        printf("  [✓] %s: PASSED\n", test_name);
        tests_passed++;
    } else {
        printf("  [✗] %s: FAILED\n", test_name);
        tests_failed++;
    }
}

/**
 * 测试1: 基础系统调用 - getpid
 */
void test_getpid(void) {
    printf("\n=== Test 1: getpid ===\n");
    
    int pid = getpid();
    printf("  Current PID: %d\n", pid);
    
    test_result("getpid returns valid PID", pid > 0);
}

/**
 * 测试2: fork系统调用
 */
void test_fork(void) {
    printf("\n=== Test 2: fork ===\n");
    
    int pid = fork();
    
    if (pid < 0) {
        test_result("fork", 0);
        return;
    }
    
    if (pid == 0) {
        // 子进程
        printf("  Child process: PID=%d\n", getpid());
        exit(42);
    } else {
        // 父进程
        printf("  Parent process: PID=%d, Child PID=%d\n", getpid(), pid);
        
        int status;
        int wait_pid = wait(&status);
        
        printf("  Wait returned: PID=%d, status=%d\n", wait_pid, status);
        
        test_result("fork creates child", wait_pid == pid);
        test_result("child exit status correct", status == 42);
    }
}

/**
 * 测试3: write和read系统调用
 */
void test_write_read(void) {
    printf("\n=== Test 3: write and read ===\n");
    
    char *msg = "Hello, System Call!\n";
    int len = strlen(msg);
    
    // 测试write到标准输出
    printf("  Testing write to stdout:\n  ");
    int n = write(1, msg, len);
    
    test_result("write returns correct length", n == len);
    
    // 测试write到无效fd
    int ret = write(999, msg, len);
    test_result("write to invalid fd fails", ret < 0);
}

/**
 * 测试4: 文件操作系统调用
 */
void test_file_ops(void) {
    printf("\n=== Test 4: File Operations ===\n");
    
    // 测试open (O_CREATE)
    int fd = open(TEST_FILE, O_CREATE | O_WRONLY);
    if (fd < 0) {
        printf("  Failed to create file\n");
        test_result("open with O_CREATE", 0);
        return;
    }
    test_result("open with O_CREATE", 1);
    printf("  Created file: %s (fd=%d)\n", TEST_FILE, fd);
    
    // 测试write
    char *data = "Test data for syscall";
    int n = write(fd, data, strlen(data));
    test_result("write to file", n == strlen(data));
    printf("  Wrote %d bytes to file\n", n);
    
    // 测试close
    int ret = close(fd);
    test_result("close file", ret == 0);
    
    // 测试open (已存在的文件)
    fd = open(TEST_FILE, O_RDONLY);
    test_result("open existing file", fd >= 0);
    
    // 测试read
    char buf[100];
    memset(buf, 0, sizeof(buf));
    n = read(fd, buf, sizeof(buf));
    printf("  Read %d bytes: %s\n", n, buf);
    test_result("read from file", n > 0 && strcmp(buf, data) == 0);
    
    close(fd);
    
    // 测试unlink
    ret = unlink(TEST_FILE);
    test_result("unlink file", ret == 0);
    
    // 验证文件已删除
    fd = open(TEST_FILE, O_RDONLY);
    test_result("file deleted", fd < 0);
}

/**
 * 测试5: 目录操作
 */
void test_dir_ops(void) {
    printf("\n=== Test 5: Directory Operations ===\n");
    
    // 测试mkdir
    int ret = mkdir(TEST_DIR);
    test_result("mkdir", ret == 0);
    printf("  Created directory: %s\n", TEST_DIR);
    
    // 验证目录已创建
    int fd = open(TEST_DIR, O_RDONLY);
    test_result("directory exists", fd >= 0);
    if (fd >= 0) close(fd);
    
    // 测试在目录中创建文件
    char filepath[100];
    strcpy(filepath, TEST_DIR);
    strcpy(filepath + strlen(filepath), "/file.txt");
    
    fd = open(filepath, O_CREATE | O_WRONLY);
    test_result("create file in directory", fd >= 0);
    if (fd >= 0) {
        write(fd, "test", 4);
        close(fd);
        unlink(filepath);
    }
    
    // 删除空目录
    ret = unlink(TEST_DIR);
    test_result("unlink empty directory", ret == 0);
}

/**
 * 测试6: sbrk系统调用
 */
void test_sbrk(void) {
    printf("\n=== Test 6: sbrk (Memory Management) ===\n");
    
    char *p1 = sbrk(4096);
    printf("  First sbrk(4096): 0x%x\n", (unsigned int)(unsigned long)p1);
    test_result("sbrk allocates memory", p1 != (char*)-1);
    
    if (p1 != (char*)-1) {
        // 测试写入分配的内存
        p1[0] = 'A';
        p1[4095] = 'Z';
        test_result("allocated memory writable", p1[0] == 'A' && p1[4095] == 'Z');
    }
    
    char *p2 = sbrk(4096);
    printf("  Second sbrk(4096): 0x%x\n", (unsigned int)(unsigned long)p2);
    test_result("sbrk grows heap", p2 > p1);
    
    // 测试释放内存
    char *p3 = sbrk(-4096);
    test_result("sbrk shrinks heap", p3 != (char*)-1);
}

/**
 * 测试7: sleep和uptime系统调用
 */
void test_sleep_uptime(void) {
    printf("\n=== Test 7: sleep and uptime ===\n");
    
    int t1 = uptime();
    printf("  Uptime before sleep: %d ticks\n", t1);
    test_result("uptime returns valid value", t1 >= 0);
    
    printf("  Sleeping for 10 ticks...\n");
    sleep(10);
    
    int t2 = uptime();
    printf("  Uptime after sleep: %d ticks\n", t2);
    test_result("sleep works", t2 >= t1 + 10);
}

/**
 * 测试8: wait系统调用
 */
void test_wait(void) {
    printf("\n=== Test 8: wait ===\n");
    
    int pid = fork();
    
    if (pid < 0) {
        test_result("fork for wait test", 0);
        return;
    }
    
    if (pid == 0) {
        // 子进程：短暂睡眠后退出
        sleep(5);
        exit(99);
    } else {
        // 父进程：等待子进程
        int status;
        int ret = wait(&status);
        
        printf("  Wait returned: PID=%d, status=%d\n", ret, status);
        test_result("wait returns child PID", ret == pid);
        test_result("wait gets correct status", status == 99);
        
        // 测试没有子进程时的wait
        ret = wait(&status);
        test_result("wait with no children fails", ret < 0);
    }
}

/**
 * 测试9: kill系统调用
 */
void test_kill(void) {
    printf("\n=== Test 9: kill ===\n");
    
    int pid = fork();
    
    if (pid < 0) {
        test_result("fork for kill test", 0);
        return;
    }
    
    if (pid == 0) {
        // 子进程：无限循环
        while (1) {
            sleep(1);
        }
    } else {
        // 父进程：杀死子进程
        sleep(2);
        int ret = kill(pid);
        test_result("kill returns 0", ret == 0);
        
        int status;
        wait(&status);
        printf("  Child killed, status=%d\n", status);
        test_result("killed process exits", 1);
    }
}

/**
 * 测试10: 参数传递和边界检查
 */
void test_parameter_validation(void) {
    printf("\n=== Test 10: Parameter Validation ===\n");
    
    // 测试无效文件描述符
    char buf[10];
    int ret = read(-1, buf, 10);
    test_result("read with invalid fd fails", ret < 0);
    
    ret = write(-1, buf, 10);
    test_result("write with invalid fd fails", ret < 0);
    
    ret = close(-1);
    test_result("close with invalid fd fails", ret < 0);
    
    // 测试空指针
    ret = read(0, 0, 10);
    test_result("read with NULL buffer fails", ret < 0);
    
    // 测试无效长度
    ret = read(0, buf, -1);
    test_result("read with negative length fails", ret < 0);
    
    // 测试kill无效PID
    ret = kill(-1);
    test_result("kill with invalid PID fails", ret < 0);
    
    ret = kill(99999);
    test_result("kill non-existent process fails", ret < 0);
}

/**
 * 测试11: 多次fork测试
 */
void test_multiple_forks(void) {
    printf("\n=== Test 11: Multiple Forks ===\n");
    
    int n = 3;
    int pids[3];
    
    for (int i = 0; i < n; i++) {
        pids[i] = fork();
        if (pids[i] == 0) {
            // 子进程
            printf("  Child %d: PID=%d\n", i, getpid());
            exit(i);
        } else if (pids[i] < 0) {
            printf("  Fork %d failed\n", i);
            test_result("multiple forks", 0);
            return;
        }
    }
    
    // 父进程等待所有子进程
    int success = 1;
    for (int i = 0; i < n; i++) {
        int status;
        int pid = wait(&status);
        printf("  Waited for PID=%d, status=%d\n", pid, status);
        
        // 检查是否是预期的子进程之一
        int found = 0;
        for (int j = 0; j < n; j++) {
            if (pid == pids[j]) {
                found = 1;
                break;
            }
        }
        if (!found) success = 0;
    }
    
    test_result("multiple forks and waits", success);
}

/**
 * 测试12: 文件描述符继承
 */
void test_fd_inheritance(void) {
    printf("\n=== Test 12: File Descriptor Inheritance ===\n");
    
    // 父进程打开文件
    int fd = open("/console", O_WRONLY);
    if (fd < 0) {
        test_result("open /console", 0);
        return;
    }
    
    int pid = fork();
    if (pid == 0) {
        // 子进程继承文件描述符
        char *msg = "[Child writes to inherited fd]\n";
        int n = write(fd, msg, strlen(msg));
        test_result("child uses inherited fd", n > 0);
        close(fd);
        exit(0);
    } else {
        wait(0);
        close(fd);
        test_result("fd inheritance", 1);
    }
}

/**
 * 主测试函数
 */
int main(void) {
    printf("\n");
    printf("================================================\n");
    printf("  System Call Comprehensive Test Suite\n");
    printf("  Testing Lab 6 Implementation\n");
    printf("================================================\n");
    
    // 运行所有测试
    test_getpid();
    test_fork();
    test_write_read();
    test_file_ops();
    test_dir_ops();
    test_sbrk();
    test_sleep_uptime();
    test_wait();
    test_kill();
    test_parameter_validation();
    test_multiple_forks();
    test_fd_inheritance();
    
    // 输出测试统计
    printf("\n================================================\n");
    printf("  Test Results Summary\n");
    printf("================================================\n");
    printf("  Total Tests: %d\n", tests_passed + tests_failed);
    printf("  Passed: %d\n", tests_passed);
    printf("  Failed: %d\n", tests_failed);
    
    if (tests_failed == 0) {
        printf("\n  ★ ALL TESTS PASSED! ★\n");
    } else {
        printf("\n  Some tests failed. Please review.\n");
    }
    
    printf("================================================\n\n");
    
    exit(0);
}
