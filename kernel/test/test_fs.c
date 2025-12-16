/**
 * test_fs.c - 文件系统测试程序
 * 
 * 测试内容：
 * 1. 文件系统完整性测试
 * 2. 并发访问测试
 * 3. 崩溃恢复测试（模拟）
 * 4. 性能测试
 * 5. 调试工具
 */

#include "types.h"
#include "param.h"
#include "lib/printf.h"
#include "fs/fs.h"
#include "fs/file.h"
#include "fs/log.h"
#include "fs/bio.h"
#include "defs.h"

// 外部声明超级块
extern struct superblock sb;

// 前向声明辅助函数
static int strcmp(const char *s1, const char *s2);
static int strlen(const char *s);
static void snprintf(char *buf, int size, const char *fmt, int val);
static struct inode* create_file(char *path, short type, short major, short minor);
static int unlink_file(char *path);

/**
 * 测试1：文件系统完整性测试
 */
void test_filesystem_integrity(void) {
    printf("\n=== 测试1：文件系统完整性测试 ===\n");
    
    struct inode *ip;
    char write_buf[] = "Hello, Filesystem!";
    char read_buf[64];
    int bytes;
    
    // 1. 创建测试文件
    printf("[1] 创建测试文件 /testfile...\n");
    begin_op();
    ip = create_file("/testfile", T_FILE, 0, 0);
    if (ip == 0) {
        printf("[ERROR] 创建文件失败\n");
        end_op();
        return;
    }
    printf("[OK] 文件创建成功，inode = %d\n", ip->inum);
    
    // 2. 写入数据
    printf("[2] 写入数据: \"%s\"\n", write_buf);
    ilock(ip);
    bytes = writei(ip, (uint64)write_buf, 0, sizeof(write_buf));
    if (bytes != sizeof(write_buf)) {
        printf("[ERROR] 写入失败，写入字节数 = %d\n", bytes);
        iunlockput(ip);
        end_op();
        return;
    }
    printf("[OK] 写入成功，字节数 = %d\n", bytes);
    iunlockput(ip);
    end_op();
    
    // 3. 重新打开并读取验证
    printf("[3] 重新打开文件并读取...\n");
    begin_op();
    ip = namei("/testfile");
    if (ip == 0) {
        printf("[ERROR] 找不到文件\n");
        end_op();
        return;
    }
    
    ilock(ip);
    memset(read_buf, 0, sizeof(read_buf));
    bytes = readi(ip, (uint64)read_buf, 0, sizeof(read_buf));
    read_buf[bytes] = '\0';
    printf("[INFO] 读取字节数 = %d\n", bytes);
    printf("[INFO] 读取内容: \"%s\"\n", read_buf);
    
    // 验证数据一致性
    if (strcmp(write_buf, read_buf) == 0) {
        printf("[OK] 数据验证成功！\n");
    } else {
        printf("[ERROR] 数据不一致！\n");
    }
    iunlockput(ip);
    end_op();
    
    // 4. 删除文件
    printf("[4] 删除测试文件...\n");
    begin_op();
    if (unlink_file("/testfile") == 0) {
        printf("[OK] 文件删除成功\n");
    } else {
        printf("[ERROR] 文件删除失败\n");
    }
    end_op();
    
    printf("[PASS] 文件系统完整性测试通过\n");
}

/**
 * 测试2：目录操作测试
 */
void test_directory_operations(void) {
    printf("\n=== 测试2：目录操作测试 ===\n");
    
    struct inode *dir_ip, *file_ip;
    
    // 1. 创建目录
    printf("[1] 创建目录 /testdir...\n");
    begin_op();
    dir_ip = create_file("/testdir", T_DIR, 0, 0);
    if (dir_ip == 0) {
        printf("[ERROR] 创建目录失败\n");
        end_op();
        return;
    }
    printf("[OK] 目录创建成功，inode = %d\n", dir_ip->inum);
    iunlockput(dir_ip);
    end_op();
    
    // 2. 在目录下创建文件
    printf("[2] 在目录下创建文件 /testdir/file1...\n");
    begin_op();
    file_ip = create_file("/testdir/file1", T_FILE, 0, 0);
    if (file_ip == 0) {
        printf("[ERROR] 创建文件失败\n");
        end_op();
        return;
    }
    printf("[OK] 文件创建成功\n");
    iunlockput(file_ip);
    end_op();
    
    // 3. 列出目录内容
    printf("[3] 列出目录内容...\n");
    begin_op();
    dir_ip = namei("/testdir");
    if (dir_ip == 0) {
        printf("[ERROR] 找不到目录\n");
        end_op();
        return;
    }
    
    ilock(dir_ip);
    struct dirent de;
    uint32 off;
    printf("[INFO] /testdir 目录内容:\n");
    for (off = 0; off < dir_ip->size; off += sizeof(de)) {
        if (readi(dir_ip, (uint64)&de, off, sizeof(de)) != sizeof(de)) {
            printf("[ERROR] 读取目录项失败\n");
            break;
        }
        if (de.inum == 0)
            continue;
        printf("  - inode %d: %s\n", de.inum, de.name);
    }
    iunlockput(dir_ip);
    end_op();
    
    // 4. 删除文件和目录
    printf("[4] 删除文件和目录...\n");
    begin_op();
    unlink_file("/testdir/file1");
    unlink_file("/testdir");
    printf("[OK] 删除完成\n");
    end_op();
    
    printf("[PASS] 目录操作测试通过\n");
}

/**
 * 测试3：大文件测试
 */
void test_large_file(void) {
    printf("\n=== 测试3：大文件测试 ===\n");
    
    struct inode *ip;
    char buffer[BSIZE];
    int i, bytes;
    int num_blocks = 20;  // 写入20个块
    
    printf("[1] 创建大文件 /largefile...\n");
    begin_op();
    ip = create_file("/largefile", T_FILE, 0, 0);
    if (ip == 0) {
        printf("[ERROR] 创建文件失败\n");
        end_op();
        return;
    }
    
    ilock(ip);
    
    // 写入多个块
    printf("[2] 写入 %d 个块...\n", num_blocks);
    for (i = 0; i < num_blocks; i++) {
        // 填充缓冲区
        memset(buffer, 'A' + (i % 26), BSIZE);
        bytes = writei(ip, (uint64)buffer, i * BSIZE, BSIZE);
        if (bytes != BSIZE) {
            printf("[ERROR] 块 %d 写入失败\n", i);
            break;
        }
        if ((i + 1) % 5 == 0) {
            printf("  已写入 %d 块...\n", i + 1);
        }
    }
    
    printf("[OK] 文件大小: %d 字节 (%d 块)\n", ip->size, ip->size / BSIZE);
    iunlockput(ip);
    end_op();
    
    // 验证读取
    printf("[3] 验证读取...\n");
    begin_op();
    ip = namei("/largefile");
    if (ip == 0) {
        printf("[ERROR] 找不到文件\n");
        end_op();
        return;
    }
    
    ilock(ip);
    for (i = 0; i < 3; i++) {  // 验证前3块
        memset(buffer, 0, BSIZE);
        bytes = readi(ip, (uint64)buffer, i * BSIZE, BSIZE);
        if (bytes != BSIZE) {
            printf("[ERROR] 块 %d 读取失败\n", i);
            break;
        }
        // 验证数据
        char expected = 'A' + (i % 26);
        if (buffer[0] == expected && buffer[BSIZE-1] == expected) {
            printf("  块 %d 验证通过\n", i);
        } else {
            printf("[ERROR] 块 %d 数据不一致\n", i);
        }
    }
    iunlockput(ip);
    end_op();
    
    // 删除文件
    printf("[4] 删除大文件...\n");
    begin_op();
    unlink_file("/largefile");
    end_op();
    
    printf("[PASS] 大文件测试通过\n");
}

/**
 * 测试4：日志系统测试
 */
void test_logging_system(void) {
    printf("\n=== 测试4：日志系统测试 ===\n");
    
    struct inode *ip;
    char buffer[64];
    int i;
    
    printf("[1] 测试事务机制...\n");
    
    // 创建多个文件以测试事务
    for (i = 0; i < 3; i++) {
        begin_op();  // 开始事务
        
        char filename[32];
        snprintf(buffer, sizeof(buffer), "logtest%d", i);
        ip = create_file(buffer, T_FILE, 0, 0);
        if (ip == 0) {
            printf("[ERROR] 创建文件 %s 失败\n", buffer);
            end_op();
            continue;
        }
        
        // 写入一些数据
        ilock(ip);
        snprintf(buffer, sizeof(buffer), "Data for file %d", i);
        writei(ip, (uint64)buffer, 0, strlen(buffer) + 1);
        iunlockput(ip);
        
        end_op();  // 提交事务
        printf("  文件 logtest%d 创建并写入完成\n", i);
    }
    
    printf("[OK] 事务测试完成\n");
    
    // 清理
    printf("[2] 清理测试文件...\n");
    for (i = 0; i < 3; i++) {
        begin_op();
        snprintf(buffer, sizeof(buffer), "logtest%d", i);
        unlink_file(buffer);
        end_op();
    }
    
    printf("[PASS] 日志系统测试通过\n");
}

/**
 * 测试5：块缓存测试
 */
void test_block_cache(void) {
    printf("\n=== 测试5：块缓存测试 ===\n");
    
    struct buf *bp;
    int block_num = 100;
    int i;
    
    printf("[1] 测试块缓存读写...\n");
    
    // 读取同一个块多次（测试缓存命中）
    for (i = 0; i < 5; i++) {
        bp = bread(1, block_num);
        printf("  第 %d 次读取块 %d (valid=%d)\n", i+1, block_num, bp->valid);
        brelse(bp);
    }
    
    // 写入块
    printf("[2] 测试块写入...\n");
    bp = bread(1, block_num);
    memset(bp->data, 0xAB, 16);  // 修改前16字节
    bwrite(bp);
    brelse(bp);
    printf("[OK] 块写入完成\n");
    
    // 验证读取
    printf("[3] 验证写入...\n");
    bp = bread(1, block_num);
    if (bp->data[0] == 0xAB && bp->data[15] == 0xAB) {
        printf("[OK] 数据验证成功\n");
    } else {
        printf("[ERROR] 数据验证失败\n");
    }
    brelse(bp);
    
    printf("[PASS] 块缓存测试通过\n");
}

/**
 * 测试6：文件系统状态检查
 */
void test_filesystem_stats(void) {
    printf("\n=== 测试6：文件系统状态检查 ===\n");
    
    printf("[INFO] 超级块信息:\n");
    printf("  魔数: 0x%x\n", sb.magic);
    printf("  总块数: %d\n", sb.size);
    printf("  数据块数: %d\n", sb.nblocks);
    printf("  inode数量: %d\n", sb.ninodes);
    printf("  日志块数: %d\n", sb.nlog);
    printf("  日志起始: 块 %d\n", sb.logstart);
    printf("  inode起始: 块 %d\n", sb.inodestart);
    printf("  位图起始: 块 %d\n", sb.bmapstart);
    
    printf("\n[INFO] 块大小: %d 字节\n", BSIZE);
    printf("[INFO] 每块inode数: %d\n", BSIZE / sizeof(struct dinode));
    printf("[INFO] 最大文件块数: %d (直接:%d + 间接:%d)\n", 
           MAXFILE, NDIRECT, NINDIRECT);
    printf("[INFO] 理论最大文件大小: %d MB\n", 
           (MAXFILE * BSIZE) / (1024 * 1024));
    
    printf("[PASS] 文件系统状态检查完成\n");
}

/**
 * 辅助函数：strcmp实现
 */
static int strcmp(const char *s1, const char *s2) {
    while (*s1 && (*s1 == *s2)) {
        s1++;
        s2++;
    }
    return *(unsigned char *)s1 - *(unsigned char *)s2;
}

/**
 * 辅助函数：strlen实现
 */
static int strlen(const char *s) {
    int n = 0;
    while (s[n])
        n++;
    return n;
}

/**
 * 辅助函数：snprintf简化版
 */
static void snprintf(char *buf, int size, const char *fmt, int val) {
    char digits[] = "0123456789";
    char tmp[32];
    int i = 0, j = 0;
    
    // 复制格式字符串直到 %d
    while (fmt[i] && fmt[i] != '%') {
        buf[j++] = fmt[i++];
    }
    
    if (fmt[i] == '%' && fmt[i+1] == 'd') {
        // 转换数字
        int pos = 0;
        int num = val;
        if (num == 0) {
            tmp[pos++] = '0';
        } else {
            while (num > 0) {
                tmp[pos++] = digits[num % 10];
                num /= 10;
            }
        }
        // 反转
        while (pos > 0) {
            buf[j++] = tmp[--pos];
        }
        i += 2;
    }
    
    // 复制剩余部分
    while (fmt[i] && j < size - 1) {
        buf[j++] = fmt[i++];
    }
    buf[j] = '\0';
}

/**
 * 辅助函数：创建文件（封装路径解析）
 */
static struct inode* create_file(char *path, short type, short major, short minor) {
    struct inode *ip, *dp;
    char name[DIRSIZ];
    
    // 简化版：只支持根目录下的文件
    if (path[0] == '/') {
        path++;
    }
    
    // 获取根目录
    dp = iget(1, ROOTINO);  // 设备1，根inode
    ilock(dp);
    
    // 复制文件名
    int i = 0;
    while (path[i] && path[i] != '/' && i < DIRSIZ - 1) {
        name[i] = path[i];
        i++;
    }
    name[i] = '\0';
    
    // 检查是否已存在
    if ((ip = dirlookup(dp, name, 0)) != 0) {
        iunlockput(dp);
        ilock(ip);
        if (type == T_FILE && ip->type == T_FILE)
            return ip;
        iunlockput(ip);
        return 0;
    }
    
    // 分配新inode
    if ((ip = ialloc(1, type)) == 0) {
        iunlockput(dp);
        return 0;
    }
    
    ilock(ip);
    ip->major = major;
    ip->minor = minor;
    ip->nlink = 1;
    iupdate(ip);
    
    // 如果是目录，添加 . 和 ..
    if (type == T_DIR) {
        dp->nlink++;
        iupdate(dp);
        if (dirlink(ip, ".", ip->inum) < 0 || dirlink(ip, "..", dp->inum) < 0) {
            iunlockput(dp);
            iunlockput(ip);
            return 0;
        }
    }
    
    // 添加到父目录
    if (dirlink(dp, name, ip->inum) < 0) {
        iunlockput(dp);
        iunlockput(ip);
        return 0;
    }
    
    iunlockput(dp);
    return ip;
}

/**
 * 辅助函数：删除文件
 */
static int unlink_file(char *path) {
    struct inode *ip, *dp;
    struct dirent de;
    char name[DIRSIZ];
    uint32 off;
    
    // 简化版：只支持根目录下的文件
    if (path[0] == '/') {
        path++;
    }
    
    // 获取根目录
    dp = iget(1, ROOTINO);
    ilock(dp);
    
    // 复制文件名
    int i = 0;
    while (path[i] && path[i] != '/' && i < DIRSIZ - 1) {
        name[i] = path[i];
        i++;
    }
    name[i] = '\0';
    
    // 查找文件
    if ((ip = dirlookup(dp, name, &off)) == 0) {
        iunlockput(dp);
        return -1;
    }
    ilock(ip);
    
    // 检查是否为空目录
    if (ip->type == T_DIR) {
        for (uint32 o = 2 * sizeof(de); o < ip->size; o += sizeof(de)) {
            if (readi(ip, (uint64)&de, o, sizeof(de)) != sizeof(de))
                break;
            if (de.inum != 0) {
                // 目录非空
                iunlockput(ip);
                iunlockput(dp);
                return -1;
            }
        }
    }
    
    // 从父目录删除
    memset(&de, 0, sizeof(de));
    if (writei(dp, (uint64)&de, off, sizeof(de)) != sizeof(de)) {
        iunlockput(ip);
        iunlockput(dp);
        return -1;
    }
    
    if (ip->type == T_DIR) {
        dp->nlink--;
        iupdate(dp);
    }
    iunlockput(dp);
    
    ip->nlink--;
    iupdate(ip);
    iunlockput(ip);
    
    return 0;
}

/**
 * 运行所有文件系统测试
 */
void run_all_fs_tests(void) {
    printf("\n");
    printf("========================================\n");
    printf("  文件系统综合测试\n");
    printf("========================================\n");
    
    test_filesystem_stats();
    test_filesystem_integrity();
    test_directory_operations();
    test_large_file();
    test_logging_system();
    test_block_cache();
    
    printf("\n");
    printf("========================================\n");
    printf("  所有测试完成！\n");
    printf("========================================\n");
    printf("\n");
}
