/**
 * test_fs.h - 文件系统测试头文件
 */

#ifndef _TEST_FS_H_
#define _TEST_FS_H_

// 运行所有文件系统测试
void run_all_fs_tests(void);

// 单独的测试函数
void test_filesystem_integrity(void);
void test_directory_operations(void);
void test_large_file(void);
void test_logging_system(void);
void test_block_cache(void);
void test_filesystem_stats(void);

#endif // _TEST_FS_H_
