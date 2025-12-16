/*实验一：UART基本输出
 * 取消注释后可运行
 */

// #include "driver/uart.h"

// void hello_world() {
//     uart_puts("Hello, Minimal OS!\n");
// }

// int main(void) {
//     // 硬件初始化（此处仅需串口）
//     uart_init();
//     hello_world();
//     while (1) {} // 死循环防止重启
//     return 0;
// }


/*实验二：Printf和ANSI控制
 * 取消注释后可运行
 */

// #include "types.h"
// #include "driver/uart.h"
// #include "lib/printf.h"
// #include "lib/ansi.h"
// #include "driver/console.h"

// int main(void) {
//     // 初始化硬件
//     uart_init();
    
//     // 清屏并显示欢迎信息
//     clear_screen();
//     set_foreground_color(2);  // 绿色
//     printf("=== MyOS Kernel Booted Successfully ===\n\n");
//     reset_color();
    
//     // 测试基本输出
//     printf("Testing basic printf functionality:\n");
//     printf("  Integer: %d\n", 42);
//     printf("  Negative: %d\n", -123);
//     printf("  Hex: 0x%x\n", 0xDEADBEEF);
//     printf("  String: %s\n", "Hello, World!");
//     printf("  Character: %c\n", 'A');
//     printf("  Pointer: %p\n", main);
    
//     // 测试边界情况
//     printf("\nTesting edge cases:\n");
//     printf("  Zero: %d\n", 0);
//     printf("  Max int: %d\n", 2147483647);
//     printf("  Min int: %d\n", -2147483648);
//     printf("  NULL string: %s\n", NULL);
    
//     // 测试颜色
//     printf("\nTesting colors:\n");
//     for (int i = 0; i < 8; i++) {
//         set_foreground_color(i);
//         printf("  Color %d: Hello World!\n", i);
//     }
//     reset_color();
//     clear_screen();

//     // 测试光标定位
//     printf("\nTesting cursor positioning:\n");
//     set_cursor_position(15, 10);
//     set_foreground_color(1);  // 红色
//     printf("This text is at row 15, column 10");
//     reset_color();

//     // 回到正常位置
//     set_cursor_position(18, 0);
//     printf("Kernel initialization complete. Ready for commands.\n");
//     printf("> ");
    
//     // 简单的命令行界面
//     char input[128];
//     while (1) {
//         console_readline(input, sizeof(input));
//         printf("You entered: %s\n", input);
//         printf("> ");
//     }
    
//     return 0;
// }


/*实验三：内存管理
 * 取消注释后可运行
 */

#include "types.h"
#include "defs.h"
#include "driver/uart.h"
#include "lib/printf.h"
#include "mm/pmm.h"
#include "test/test_mem.h"

int main(void)
{
    uart_init();
    
    printf("\n");
    printf("========================================\n");
    printf("  RISC-V OS - 实验3: 内存管理\n");
    printf("========================================\n");
    printf("\n");
    
    printf("实验目标：\n");
    printf("  1. 实现物理内存管理器\n");
    printf("  2. 实现页表管理\n");
    printf("  3. 实现虚拟内存管理\n");
    printf("\n");
    
    // 初始化物理内存管理器
    printf("[阶段1] 初始化物理内存管理器...\n");
    pmm_init();
    printf("\n");
    
    // 运行内存管理测试
    printf("[阶段2] 运行内存管理测试...\n");
    test_memory();
    
    printf("\n");
    printf("========================================\n");
    printf("  实验3完成！\n");
    printf("========================================\n");
    printf("\n");
    
    // 保持系统运行
    printf("系统继续运行，按Ctrl-A X退出QEMU...\n");
    while(1) {
        asm volatile("wfi");
    }
    
    return 0;
}


/*实验四：中断处理与时钟管理
 * 取消注释后可运行
 */

// #include "types.h"
// #include "driver/uart.h"
// #include "lib/printf.h"
// #include "mm/pmm.h"
// #include "test/test_trap.h"

// int main(void)
// {
//     uart_init();
    
//     printf("\n");
//     printf("========================================\n");
//     printf("  RISC-V OS - 实验4: 中断处理与时钟管理\n");
//     printf("========================================\n");
//     printf("\n");
   
//     printf("实验目标：\n");
//     printf("  1. 理解RISC-V中断架构\n");
//     printf("  2. 实现中断处理框架\n");
//     printf("  3. 实现时钟中断驱动\n");
//     printf("  4. 测试异常处理机制\n");
//     printf("\n");
   
//     // 初始化物理内存管理器（中断系统需要）
//     printf("[阶段1] 初始化物理内存管理器...\n");
//     pmm_init();
//     printf("\n");
   
//     // 运行中断和时钟测试
//     printf("[阶段2] 运行中断系统测试...\n");
//     test_trap_system();
   
//     printf("\n");
//     printf("========================================\n");
//     printf("  实验4完成！\n");
//     printf("========================================\n");
//     printf("\n实验总结：\n");
//     printf("✓ 中断委托：M模式委托给S模式\n");
//     printf("✓ 中断向量：kernelvec实现上下文保存\n");
//     printf("✓ 时钟中断：基于SBI的定时器\n");
//     printf("✓ 异常处理：完整的异常分发机制\n");
//     printf("✓ CSR操作：所有必需的寄存器访问\n");
//     printf("\n");
   
//     // 保持系统运行，继续响应时钟中断
//     printf("系统继续运行，按Ctrl-A X退出QEMU...\n");
//     while(1) {
//         asm volatile("wfi");  // Wait for interrupt
//     }
   
//     return 0;
// }


/*实验五：进程管理与调度
 * 取消注释后可运行
 */

// #include "types.h"
// #include "defs.h"
// #include "driver/uart.h"
// #include "lib/printf.h"
// #include "mm/pmm.h"
// #include "mm/vm.h"
// #include "proc.h"
// #include "proc/sched.h"
// #include "param.h"

// int main(void)
// {
//     uart_init();
   
//     printf("\n");
//     printf("========================================\n");
//     printf("  RISC-V OS - 实验5: 进程管理与调度\n");
//     printf("========================================\n");
//     printf("\n");
   
//     printf("实验目标：\n");
//     printf("  1. 理解进程抽象和PCB设计\n");
//     printf("  2. 实现fork系统调用\n");
//     printf("  3. 实现多种调度算法\n");
//     printf("  4. 实现同步原语\n");
//     printf("  5. 完整的进程生命周期管理\n");
//     printf("\n");
   
//     // 初始化物理内存管理器
//     printf("[阶段1] 初始化物理内存管理器...\n");
//     pmm_init();
//     printf("  ✓ PMM初始化完成\n");
//     pmm_stats();
//     printf("\n");
   
//     // 初始化进程管理系统
//     printf("[阶段2] 初始化进程管理系统...\n");
//     proc_init();
//     printf("  ✓ 进程表初始化完成 (最大进程数: %d)\n", NPROC);
//     printf("  ✓ 进程锁初始化完成\n");
//     printf("  ✓ PID分配器就绪\n");
//     printf("\n");
   
//     // 初始化调度器
//     printf("[阶段3] 初始化调度器...\n");
//     sched_init();
//     printf("  ✓ 支持的调度算法：\n");
//     printf("    - Round Robin (RR)\n");
//     printf("    - Priority Scheduling\n");
//     printf("    - Multi-Level Feedback Queue (MLFQ)\n");
//     printf("    - Completely Fair Scheduler (CFS)\n");
//     printf("  ✓ 默认调度策略: MLFQ\n");
//     printf("\n");
   
//     // 运行测试
//     printf("[阶段4] 运行测试程序...\n");
//     printf("\n");
//     test_process_system();
   
//     printf("\n");
//     printf("========================================\n");
//     printf("  实验5完成！\n");
//     printf("========================================\n");
//     printf("\n");
   
//     printf("实验总结：\n");
//     printf("  ✓ 进程结构体扩展（优先级、调度信息、父子关系）\n");
//     printf("  ✓ 上下文切换（保存ra,sp,s0-s11寄存器）\n");
//     printf("  ✓ 多种调度算法（RR, Priority, MLFQ, CFS）\n");
//     printf("\n");
   
//     // 保持系统运行
//     printf("系统继续运行，按Ctrl-A X退出QEMU...\n");
//     printf("\n");
   
//     while(1) {
//         asm volatile("wfi");
//     }
   
//     return 0;
// }


/*实验六：系统调用
 * 取消注释后可运行
 */

// #include "types.h"
// #include "defs.h"
// #include "driver/uart.h"
// #include "lib/printf.h"
// #include "mm/pmm.h"
// #include "mm/vm.h"
// #include "proc.h"
// #include "param.h"
// #include "test/test_syscall.h"

// int main(void)
// {
//     uart_init();
    
//     printf("\n");
//     printf("========================================\n");
//     printf("  RISC-V OS - 实验6: 系统调用\n");
//     printf("========================================\n");
//     printf("\n");
    
//     printf("实验目标：\n");
//     printf("  1. 理解系统调用的实现原理\n");
//     printf("  2. 实现系统调用分发机制\n");
//     printf("  3. 实现参数传递和验证\n");
//     printf("  4. 实现基本系统调用\n");
//     printf("\n");
    
//     // 初始化物理内存管理器
//     printf("[阶段1] 初始化物理内存管理器...\n");
//     pmm_init();
//     printf("\n");
    
//     // 初始化内核虚拟内存
//     printf("[阶段2] 初始化内核虚拟内存...\n");
//     kvminit();
//     printf("\n");
    
//     // 初始化进程系统
//     printf("[阶段3] 初始化进程系统...\n");
//     proc_init();
//     printf("  ✓ 进程表初始化完成 (最大进程数: %d)\n", NPROC);
//     printf("  ✓ 进程锁初始化完成\n");
//     printf("  ✓ PID分配器就绪\n");
//     printf("\n");
    
//     // 运行系统调用测试
//     printf("[阶段4] 运行系统调用测试...\n");
//     printf("\n");
//     test_syscall_system();
    
//     printf("\n");
//     printf("========================================\n");
//     printf("  实验6完成！\n");
//     printf("========================================\n");
//     printf("\n");
    
//     printf("实验总结：\n");
//     printf("  ✓ 系统调用框架（syscall.c）\n");
//     printf("  ✓ 参数传递机制（argint, argaddr, argstr）\n");
//     printf("  ✓ 用户内存访问（copyout, copyin）\n");
//     printf("\n");
    
//     // 保持系统运行
//     printf("系统继续运行，按Ctrl-A X退出QEMU...\n");
//     printf("\n");
    
//     while(1) {
//         asm volatile("wfi");
//     }
    
//     return 0;
// }


/*实验七：文件系统
 * 取消注释后可运行
 * 当前激活状态：正在运行
 */
 
// #include "types.h"
// #include "defs.h"
// #include "driver/uart.h"
// #include "lib/printf.h"
// #include "lib/ansi.h"
// #include "mm/pmm.h"
// #include "mm/vm.h"
// #include "proc.h"
// #include "fs/fs.h"
// #include "fs/file.h"
// #include "fs/bio.h"
// #include "fs/log.h"
// #include "driver/virtio.h"
// #include "test/test_fs.h"

// // 外部声明
// extern struct superblock sb;  // 定义在 fs.c 中

// /**
//  * 测试文件系统基本功能
//  */
// void test_fs_basic(void) {
//     struct inode *root;
//     struct dirent de;
//     int off;
    
//     printf("[TEST] 读取根目录 (inode 1)...\n");
    
//     // 获取根目录的inode
//     root = iget(1, 1);  // 设备号1，inode号1
//     if (root == 0) {
//         printf("[ERROR] 无法获取根目录\n");
//         return;
//     }
    
//     ilock(root);
    
//     if (root->type != T_DIR) {
//         printf("[ERROR] inode 1 不是目录\n");
//         iunlockput(root);
//         return;
//     }
    
//     printf("[OK] 根目录类型正确\n");
//     printf("[INFO] 根目录大小: %d 字节\n", root->size);
    
//     // 读取根目录项
//     printf("[INFO] 根目录内容:\n");
//     for (off = 0; off < root->size; off += sizeof(de)) {
//         if (readi(root, (uint64)&de, off, sizeof(de)) != sizeof(de)) {
//             printf("[ERROR] 读取目录项失败\n");
//             break;
//         }
//         if (de.inum == 0)
//             continue;
//         printf("  - inode %d: %s\n", de.inum, de.name);
//     }
    
//     iunlockput(root);
//     printf("[OK] 文件系统基本测试通过\n");
// }

// /**
//  * 实验7主函数：文件系统
//  */
// int main(void)
// {
//     // 初始化UART，确保可以输出
//     uart_init();
    
//     printf("\n");
//     printf("========================================\n");
//     printf("  RISC-V OS - 实验7: 文件系统\n");
//     printf("========================================\n");
//     printf("\n");
    
//     printf("实验目标：\n");
//     printf("  1. 实现VirtIO磁盘驱动\n");
//     printf("  2. 实现块缓存层\n");
//     printf("  3. 实现日志系统\n");
//     printf("  4. 实现文件系统核心\n");
//     printf("  5. 测试文件操作\n");
//     printf("\n");
    
//     // 初始化物理内存管理器
//     printf("[阶段1] 初始化物理内存管理器...\n");
//     pmm_init();
//     printf("\n");
    
//     // 初始化VirtIO磁盘
//     printf("[阶段2] 初始化VirtIO磁盘驱动...\n");
//     virtio_disk_init();
//     printf("\n");
    
//     // 初始化块缓存
//     printf("[阶段3] 初始化块缓存...\n");
//     bio_init();
//     printf("\n");
    
//     // 初始化文件表
//     printf("[阶段4] 初始化文件表...\n");
//     file_init();
//     printf("\n");
    
//     // 读取超级块并初始化文件系统
//     printf("[阶段5] 读取超级块...\n");
//     fs_init(1);  // 设备号1，这个函数会读取sb
//     printf("\n");
    
//     // 初始化日志系统（需要超级块信息）
//     printf("[阶段6] 初始化日志系统...\n");
//     log_init(1, &sb);
//     printf("\n");
    
//     // 运行综合测试
//     printf("[阶段7] 运行文件系统综合测试...\n");
//     run_all_fs_tests();
//     printf("\n");
    
//     printf("\n");
//     printf("========================================\n");
//     printf("  文件系统初始化完成！\n");
//     printf("========================================\n");
//     printf("\n");
    
//     printf("学习建议：\n");
//     printf("  1. 查看 kernel/fs/*.c 的实现\n");
//     printf("  2. 理解inode缓存机制\n");
//     printf("  3. 研究日志系统的WAL原理\n");
//     printf("\n");
    
//     // 保持系统运行
//     printf("系统继续运行，按Ctrl-A X退出QEMU...\n");
//     printf("\n");
    
//     while(1) {
//         asm volatile("wfi");
//     }
    
//     return 0;
// }