/*═══════════════════════════════════════════════════════════════
 * 实验一：UART基本输出
 * 【验收指导】本实验展示最基础的硬件输出功能
 * 取消注释后可运行
 *═══════════════════════════════════════════════════════════════
 * 
 * 【验收要点1】理解UART串口初始化
 *   - 位置：kernel/driver/uart.c -> uart_init()
 *   - 说明：配置NS16550A UART控制器，波特率115200，8N1格式
 *   - 验收：运行后能在QEMU控制台看到输出
 * 
 * 【验收要点2】基本字符串输出
 *   - 位置：kernel/driver/uart.c -> uart_puts()
 *   - 说明：通过UART发送字符串到控制台
 *   - 验收：能输出"Hello, Minimal OS!"
 * 
 * 【实验目标】
 *   ✓ 掌握RISC-V内存映射I/O访问方式
 *   ✓ 理解UART寄存器配置
 *   ✓ 实现最基本的输出功能
 * 
 * 【下一步】完成后查看实验二，学习格式化输出
 *═══════════════════════════════════════════════════════════════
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


/*═══════════════════════════════════════════════════════════════
 * 实验二：Printf和ANSI控制
 * 【验收指导】实现格式化输出和终端控制
 * 取消注释后可运行
 *═══════════════════════════════════════════════════════════════
 * 
 * 【验收要点1】printf格式化输出实现
 *   - 位置：kernel/lib/printf.c -> printf()
 *   - 说明：支持%d, %x, %s, %c, %p等格式符
 *   - 验收：正确显示整数、十六进制、字符串、指针
 *   - 关键代码：kernel/lib/number.c (数字转换算法)
 * 
 * 【验收要点2】ANSI转义序列控制
 *   - 位置：kernel/lib/ansi.c
 *   - 说明：实现清屏、颜色控制、光标定位
 *   - 验收：能显示8种颜色，光标能精确定位
 *   - 关键函数：clear_screen(), set_foreground_color(), set_cursor_position()
 * 
 * 【验收要点3】简单命令行输入
 *   - 位置：kernel/driver/console.c -> console_readline()
 *   - 说明：支持行编辑，回显用户输入
 *   - 验收：能读取用户输入并回显
 * 
 * 【实验目标】
 *   ✓ 实现类似Linux内核的printk功能
 *   ✓ 掌握ANSI转义序列规范
 *   ✓ 理解字符串格式化原理
 * 
 * 【下一步】完成后查看实验三，进入内存管理核心
 *═══════════════════════════════════════════════════════════════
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


/*═══════════════════════════════════════════════════════════════
 * 实验三：内存管理
 * 【验收指导】操作系统核心功能 - 物理/虚拟内存管理
 * 取消注释后可运行（当前激活状态）
 *═══════════════════════════════════════════════════════════════
 * 
 * 【验收要点1】物理内存管理器(PMM)初始化
 *   - 位置：kernel/mm/pmm.c -> pmm_init() (第46-127行)
 *   - 说明：管理128MB物理内存，页大小4KB，总计32768页
 *   - 验收：
 *     ① 检查内存范围计算：从内核结束到PHYSTOP(0x88000000)
 *     ② 验证空闲链表构建：所有页面串成链表
 *     ③ 观察输出：显示总页数和可用内存大小
 *   - 数据结构：kernel/mm/pmm.h -> struct free_page (链表节点)
 * 
 * 【验收要点2】页面分配与释放
 *   - 位置：kernel/mm/pmm.c -> kalloc(), kfree()
 *   - 说明：按4KB单位分配/释放物理页
 *   - 验收：
 *     ① 测试分配：test_mem.c -> test_physical_memory()
 *     ② 检查释放后可重新分配
 *     ③ 验证内存统计信息正确
 *   - 关键：自旋锁保护并发访问
 * 
 * 【验收要点3】虚拟内存地址转换
 *   - 位置：kernel/mm/vm.c
 *   - 说明：三级页表(Sv39)，支持512GB虚拟地址空间
 *   - 验收：
 *     ① walk()函数正确遍历三级页表
 *     ② mappages()建立虚拟地址到物理地址映射
 *     ③ 测试：test_mem.c -> test_pagetable_basic()
 *   - 关键概念：PTE权限位(V, R, W, X, U)
 * 
 * 【验收要点4】内核页表管理
 *   - 位置：kernel/mm/kvm.c -> kvminit(), kvmmap()
 *   - 说明：设置内核虚拟内存布局
 *   - 验收：
 *     ① UART等设备正确映射
 *     ② 内核代码段/数据段权限正确
 *     ③ 检查memlayout.h中的地址定义
 * 
 * 【测试流程】
 *   main() -> pmm_init() -> test_memory() -> 多项子测试
 * 
 * 【实验目标】
 *   ✓ 理解分页内存管理机制
 *   ✓ 掌握RISC-V Sv39页表结构
 *   ✓ 实现虚拟地址到物理地址映射
 * 
 * 【下一步】完成后查看实验四，学习中断处理
 *═══════════════════════════════════════════════════════════════
 */

// #include "types.h"
// #include "defs.h"
// #include "driver/uart.h"
// #include "lib/printf.h"
// #include "mm/pmm.h"
// #include "test/test_mem.h"

// int main(void)
// {
//     uart_init();
    
//     printf("\n");
//     printf("========================================\n");
//     printf("  RISC-V OS - 实验3: 内存管理\n");
//     printf("========================================\n");
//     printf("\n");
    
//     printf("实验目标：\n");
//     printf("  1. 实现物理内存管理器\n");
//     printf("  2. 实现页表管理\n");
//     printf("  3. 实现虚拟内存管理\n");
//     printf("\n");
    
//     // ═══【验收检查点1】物理内存管理器初始化═══
//     // 下一步验收位置：kernel/mm/pmm.c:46 (pmm_init函数)
//     printf("[阶段1] 初始化物理内存管理器...\n");
//     pmm_init();  // → 转到 kernel/mm/pmm.c 查看详细实现
//     printf("\n");
    
//     // ═══【验收检查点2】内存管理综合测试═══
//     // 下一步验收位置：kernel/test/test_mem.c:96 (test_memory函数)
//     // 包含：物理内存测试、地址计算测试、页表测试
//     printf("[阶段2] 运行内存管理测试...\n");
//     test_memory();  // → 转到 kernel/test/test_mem.c 查看测试详情
    
//     printf("\n");
//     printf("========================================\n");
//     printf("  实验3完成！\n");
//     printf("========================================\n");
//     printf("\n");
    
//     // 保持系统运行
//     printf("系统继续运行，按Ctrl-A X退出QEMU...\n");
//     while(1) {
//         asm volatile("wfi");
//     }
    
//     return 0;
// }


/*═══════════════════════════════════════════════════════════════
 * 实验四：中断处理与时钟管理
 * 【验收指导】实现RISC-V中断/异常处理机制
 * 取消注释后可运行
 *═══════════════════════════════════════════════════════════════
 * 
 * 【验收要点1】中断系统初始化
 *   - 位置：kernel/core/trap.c -> trapinit(), trapinithart()
 *   - 说明：配置中断委托、设置中断向量、启用S模式中断
 *   - 验收：
 *     ① 检查stvec寄存器设置为kernelvec地址
 *     ② 验证中断委托：M模式委托给S模式
 *     ③ 确认sie寄存器启用时钟/软件/外部中断
 *   - 关键CSR：stvec, sie, sstatus, sip
 * 
 * 【验收要点2】中断向量与上下文保存
 *   - 位置：kernel/arch/riscv/kernelvec.S
 *   - 说明：汇编实现中断入口，保存32个通用寄存器
 *   - 验收：
 *     ① 理解栈帧布局：256字节保存所有寄存器
 *     ② 验证上下文恢复：中断返回后程序正常继续
 *     ③ 检查寄存器保存顺序
 *   - 关键指令：csrrw交换sp、sd/ld保存/恢复寄存器
 * 
 * 【验收要点3】时钟中断实现
 *   - 位置：kernel/core/timer.c -> timerinit(), timer_handler()
 *   - 说明：基于SBI的定时器，10ms周期性触发
 *   - 验收：
 *     ① 观察时钟中断周期性输出
 *     ② 检查时间片计数：每秒100次中断
 *     ③ 验证SBI调用：sbi_set_timer()
 *   - 测试：运行后应看到"Tick: X"输出
 * 
 * 【验收要点4】异常处理机制
 *   - 位置：kernel/core/trap.c -> kerneltrap(), usertrap()
 *   - 说明：分发不同类型的中断和异常
 *   - 验收：
 *     ① 测试非法指令异常
 *     ② 验证页错误处理
 *     ③ 检查scause寄存器解析
 *   - 异常类型：指令地址不对齐、非法指令、缺页等
 * 
 * 【验收要点5】CSR寄存器操作
 *   - 位置：kernel/arch/riscv/riscv.h
 *   - 说明：内联汇编读写控制状态寄存器
 *   - 验收：检查r_sstatus(), w_stvec()等函数实现
 *   - 关键CSR：
 *     • sstatus - 中断使能位
 *     • stvec   - 中断向量基址
 *     • scause  - 中断/异常原因
 *     • sepc    - 异常返回地址
 *     • stval   - 异常相关值
 * 
 * 【测试流程】
 *   test_trap_system() -> 多项中断测试
 * 
 * 【实验目标】
 *   ✓ 掌握RISC-V特权级中断架构
 *   ✓ 实现完整的中断处理流程
 *   ✓ 理解上下文切换机制
 * 
 * 【下一步】完成后查看实验五，实现进程管理
 *═══════════════════════════════════════════════════════════════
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
   
//     // ═══【验收检查点1】初始化依赖模块═══
//     printf("[阶段1] 初始化物理内存管理器...\n");
//     pmm_init();  // 中断处理需要动态分配内存
//     printf("\n");
   
//     // ═══【验收检查点2】中断系统综合测试═══
//     // 下一步验收位置：kernel/test/test_trap.c:195 (test_trap_system)
//     printf("[阶段2] 运行中断系统测试...\n");
//     test_trap_system();  // → 转到 kernel/test/test_trap.c 查看测试详情
   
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


/*═══════════════════════════════════════════════════════════════
 * 实验五：进程管理与调度
 * 【验收指导】操作系统核心 - 多进程并发执行
 * 取消注释后可运行
 *═══════════════════════════════════════════════════════════════
 * 
 * 【验收要点1】进程控制块(PCB)设计
 *   - 位置：kernel/include/proc.h -> struct proc
 *   - 说明：定义进程的所有属性和状态
 *   - 验收：
 *     ① 检查基本字段：pid, state, parent, pagetable
 *     ② 调度信息：priority, time_slice, vruntime (CFS用)
 *     ③ 上下文：struct context保存ra,sp,s0-s11寄存器
 *     ④ 进程状态：UNUSED, USED, SLEEPING, RUNNABLE, RUNNING, ZOMBIE
 *   - 关键概念：进程是资源分配和调度的基本单位
 * 
 * 【验收要点2】进程初始化和分配
 *   - 位置：kernel/proc/proc.c -> proc_init(), allocproc()
 *   - 说明：初始化进程表，分配新进程
 *   - 验收：
 *     ① proc_init()初始化进程表和锁
 *     ② allocproc()分配空闲进程槽
 *     ③ PID分配算法：递增分配，避免重复
 *     ④ 内核栈分配：每个进程4KB独立栈
 *   - 进程表大小：NPROC (通常64个)
 * 
 * 【验收要点3】上下文切换机制
 *   - 位置：kernel/proc/swtch.S
 *   - 说明：汇编实现进程切换，保存/恢复寄存器
 *   - 验收：
 *     ① 理解调用者保存vs被调用者保存寄存器
 *     ② swtch(old, new)交换两个context
 *     ③ 只需保存s0-s11, ra, sp (14个寄存器)
 *     ④ 临时寄存器t0-t6由编译器处理
 *   - 关键：ra保存返回地址，切换后从新位置继续
 * 
 * 【验收要点4】调度器实现
 *   - 位置：kernel/proc/sched.c
 *   - 说明：实现多种调度算法
 *   - 验收：
 *     ① Round Robin (RR)：轮转调度，时间片10ms
 *     ② Priority：优先级调度，高优先级先运行
 *     ③ MLFQ：多级反馈队列，动态调整优先级
 *     ④ CFS：完全公平调度，基于虚拟运行时间
 *   - 关键函数：scheduler(), yield(), sched()
 * 
 * 【验收要点5】fork系统调用
 *   - 位置：kernel/core/sysproc.c -> sys_fork()
 *   - 说明：创建子进程，复制父进程状态
 *   - 验收：
 *     ① 复制父进程页表：uvmcopy()
 *     ② 复制trapframe：保存用户态寄存器
 *     ③ 设置返回值：父进程返回pid，子进程返回0
 *     ④ 建立父子关系：parent指针
 * 
 * 【验收要点6】同步原语
 *   - 位置：kernel/sync/
 *   - 说明：实现进程同步机制
 *   - 验收：
 *     ① 自旋锁：kernel/sync/spinlock.c
 *     ② 信号量：kernel/sync/sem.c
 *     ③ sleep/wakeup：kernel/proc/proc.c
 *     ④ 避免lost wakeup问题
 * 
 * 【测试流程】
 *   main() -> proc_init() -> sched_init() -> test_process_system()
 * 
 * 【实验目标】
 *   ✓ 理解进程抽象和PCB设计
 *   ✓ 掌握上下文切换原理
 *   ✓ 实现多种调度算法
 *   ✓ 理解进程同步机制
 * 
 * 【下一步】完成后查看实验六，实现系统调用接口
 *═══════════════════════════════════════════════════════════════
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
   
//     // ═══【验收检查点2】进程管理系统初始化═══
//     // 下一步验收位置：kernel/proc/proc.c -> proc_init()
//     printf("[阶段2] 初始化进程管理系统...\n");
//     proc_init();  // → 转到 kernel/proc/proc.c 查看进程表初始化
//     printf("  ✓ 进程表初始化完成 (最大进程数: %d)\n", NPROC);
//     printf("  ✓ 进程锁初始化完成\n");
//     printf("  ✓ PID分配器就绪\n");
//     printf("\n");
   
//     // ═══【验收检查点3】调度器初始化═══
//     // 下一步验收位置：kernel/proc/sched.c -> sched_init()
//     printf("[阶段3] 初始化调度器...\n");
//     sched_init();  // → 转到 kernel/proc/sched.c 查看调度算法实现
//     printf("  ✓ 支持的调度算法：\n");
//     printf("    - Round Robin (RR)\n");
//     printf("    - Priority Scheduling\n");
//     printf("    - Multi-Level Feedback Queue (MLFQ)\n");
//     printf("    - Completely Fair Scheduler (CFS)\n");
//     printf("  ✓ 默认调度策略: MLFQ\n");
//     printf("\n");
   
//     // ═══【验收检查点4】进程系统综合测试═══
//     // 下一步验收位置：kernel/test/test_proc.c:180 (test_process_system)
//     printf("[阶段4] 运行测试程序...\n");
//     printf("\n");
//     test_process_system();  // → 转到 kernel/test/test_proc.c 查看测试详情
   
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


/*═══════════════════════════════════════════════════════════════
 * 实验六：系统调用
 * 【验收指导】用户态与内核态交互接口
 * 取消注释后可运行
 *═══════════════════════════════════════════════════════════════
 * 
 * 【验收要点1】系统调用分发框架
 *   - 位置：kernel/core/syscall.c -> syscall()
 *   - 说明：根据系统调用号分发到具体处理函数
 *   - 验收：
 *     ① 检查syscalls[]函数指针数组
 *     ② 验证系统调用号定义：kernel/include/syscall.h
 *     ③ 理解ecall指令触发系统调用
 *     ④ 从a7寄存器获取系统调用号
 *   - 系统调用流程：用户态ecall -> usertrap() -> syscall()
 * 
 * 【验收要点2】参数传递机制
 *   - 位置：kernel/core/syscall.c
 *   - 说明：从trapframe获取系统调用参数
 *   - 验收：
 *     ① argint()：获取整数参数(a0-a5寄存器)
 *     ② argaddr()：获取地址参数
 *     ③ argstr()：获取字符串参数
 *     ④ 参数传递约定：最多6个参数通过寄存器
 *   - 返回值：通过a0寄存器返回
 * 
 * 【验收要点3】用户内存访问
 *   - 位置：kernel/mm/vm.c
 *   - 说明：内核安全访问用户空间内存
 *   - 验收：
 *     ① copyout()：内核数据复制到用户空间
 *     ② copyin()：用户数据复制到内核空间
 *     ③ copyinstr()：复制用户字符串
 *     ④ 地址验证：检查用户地址合法性
 *   - 安全性：防止用户传递非法地址
 * 
 * 【验收要点4】进程相关系统调用
 *   - 位置：kernel/core/sysproc.c
 *   - 说明：实现进程管理系统调用
 *   - 验收：
 *     ① sys_fork()：创建子进程
 *     ② sys_exit()：终止进程
 *     ③ sys_wait()：等待子进程
 *     ④ sys_kill()：发送信号
 *     ⑤ sys_getpid()：获取进程ID
 * 
 * 【验收要点5】文件相关系统调用
 *   - 位置：kernel/core/sysfile.c
 *   - 说明：实现文件I/O系统调用
 *   - 验收：
 *     ① sys_open()：打开文件
 *     ② sys_read()：读取文件
 *     ③ sys_write()：写入文件
 *     ④ sys_close()：关闭文件
 *     ⑤ 文件描述符管理
 * 
 * 【验收要点6】内存相关系统调用
 *   - 位置：kernel/core/sysmem.c
 *   - 说明：动态内存管理
 *   - 验收：
 *     ① sys_sbrk()：扩展进程堆空间
 *     ② 检查内存分配是否成功
 *     ③ 验证页表更新正确
 * 
 * 【测试流程】
 *   test_syscall_system() -> 测试各类系统调用
 * 
 * 【实验目标】
 *   ✓ 理解系统调用实现原理
 *   ✓ 掌握特权级切换机制
 *   ✓ 实现参数传递和验证
 * 
 * 【下一步】完成后查看实验七，实现文件系统
 *═══════════════════════════════════════════════════════════════
 */

#include "types.h"
#include "defs.h"
#include "driver/uart.h"
#include "lib/printf.h"
#include "mm/pmm.h"
#include "mm/vm.h"
#include "proc.h"
#include "param.h"
#include "test/test_syscall.h"
#include "test/test_syscall_advanced.h"

int main(void)
{
    uart_init();
    
    // 初始化CPU ID（使用tp寄存器，单核系统为0）
    w_tp(0);
    
    printf("\n");
    printf("========================================\n");
    printf("  RISC-V OS - 实验6: 系统调用\n");
    printf("========================================\n");
    printf("\n");
    
    printf("实验目标：\n");
    printf("  1. 理解系统调用的实现原理\n");
    printf("  2. 实现系统调用分发机制\n");
    printf("  3. 实现参数传递和验证\n");
    printf("  4. 实现基本系统调用\n");
    printf("\n");
    
    // 初始化物理内存管理器
    printf("[阶段1] 初始化物理内存管理器...\n");
    pmm_init();
    printf("\n");
    
    // ═══【验收检查点2】内核虚拟内存初始化═══
    // 下一步验收位置：kernel/mm/kvm.c -> kvminit()
    printf("[阶段2] 初始化内核虚拟内存...\n");
    kvminit();  // → 转到 kernel/mm/kvm.c 查看内核页表设置
    printf("\n");
    
    // ═══【验收检查点3】进程系统初始化═══
    printf("[阶段3] 初始化进程系统...\n");
    proc_init();
    printf("  ✓ 进程表初始化完成 (最大进程数: %d)\n", NPROC);
    printf("  ✓ 进程锁初始化完成\n");
    printf("  ✓ PID分配器就绪\n");
    printf("\n");
    
    // ═══【验收检查点4】系统调用测试═══
    // 下一步验收位置：kernel/test/test_syscall.c:210
    // 同时查看：kernel/core/syscall.c (系统调用分发)
    printf("[阶段4] 运行系统调用测试...\n");
    printf("\n");
    test_syscall_system();  // → 转到 kernel/test/test_syscall.c
    
    printf("\n");
    printf("[阶段5] 运行高级系统调用测试...\n");
    test_syscall_advanced_all();  // 测试系统调用框架
    
    printf("\n");
    printf("[阶段6] 创建用户进程并测试用户态系统调用...\n");
    
    // 创建第一个用户进程
    int pid = userinit();
    if(pid < 0) {
        printf("ERROR: Failed to create user process\n");
        while(1) {
            asm volatile("wfi");
        }
    }
    
    printf("\n");
    printf("========================================\n");
    printf("  实验6完成！\n");
    printf("========================================\n");
    printf("\n");
    
    printf("实验总结：\n");
    printf("  ✓ 系统调用框架（syscall.c）\n");
    printf("  ✓ 参数传递机制（argint, argaddr, argstr）\n");
    printf("  ✓ 用户内存访问（copyout, copyin）\n");
    printf("  ✓ 用户态进程创建和系统调用执行\n");
    printf("\n");
    
    printf("========================================\n");
    printf("  启动调度器，运行用户进程...\n");
    printf("========================================\n");
    printf("\n");
    
    // 启动调度器（不会返回）
    scheduler();
    
    return 0;
}


/*═══════════════════════════════════════════════════════════════
 * 实验七：文件系统
 * 【验收指导】持久化存储 - 完整的文件系统实现
 * 取消注释后可运行
 *═══════════════════════════════════════════════════════════════
 * 
 * 【验收要点1】VirtIO磁盘驱动
 *   - 位置：kernel/driver/virtio_disk.c
 *   - 说明：QEMU虚拟磁盘驱动，支持DMA传输
 *   - 验收：
 *     ① virtio_disk_init()检测设备并初始化
 *     ② 验证设备特性协商
 *     ③ 配置virtqueue (描述符环、可用环、已用环)
 *     ④ 测试读写扇区：virtio_disk_rw()
 *   - 关键概念：VirtIO规范、描述符链、中断通知
 * 
 * 【验收要点2】块缓存层(Buffer Cache)
 *   - 位置：kernel/fs/bio.c
 *   - 说明：缓存磁盘块，减少I/O次数
 *   - 验收：
 *     ① bio_init()初始化缓存块数组
 *     ② bread()读取缓存块（命中则直接返回）
 *     ③ bwrite()写入缓存块到磁盘
 *     ④ brelse()释放缓存块引用
 *     ⑤ LRU替换策略
 *   - 缓冲区数量：NBUF (通常30个)
 * 
 * 【验收要点3】日志系统(Logging)
 *   - 位置：kernel/fs/log.c
 *   - 说明：实现WAL(Write-Ahead Logging)，保证崩溃一致性
 *   - 验收：
 *     ① log_init()初始化日志区域
 *     ② begin_op()开始文件系统操作
 *     ③ log_write()记录修改到日志
 *     ④ end_op()提交或回滚事务
 *     ⑤ 崩溃恢复：recover_from_log()
 *   - 日志大小：LOGSIZE (通常30个块)
 * 
 * 【验收要点4】inode层
 *   - 位置：kernel/fs/fs.c
 *   - 说明：管理文件元数据和数据块
 *   - 验收：
 *     ① iget()获取inode缓存
 *     ② ilock()锁定inode并从磁盘读取
 *     ③ readi()/writei()读写文件数据
 *     ④ ialloc()分配新inode
 *     ⑤ 直接块/间接块寻址
 *   - inode结构：type, size, nlink, addrs[]
 * 
 * 【验收要点5】目录操作
 *   - 位置：kernel/fs/fs.c
 *   - 说明：目录是特殊的文件，存储目录项
 *   - 验收：
 *     ① dirlookup()查找目录项
 *     ② dirlink()添加目录项
 *     ③ 目录项结构：inum, name[14]
 *     ④ 根目录固定为inode 1
 * 
 * 【验收要点6】文件描述符层
 *   - 位置：kernel/fs/file.c
 *   - 说明：管理打开的文件
 *   - 验收：
 *     ① filealloc()分配文件结构
 *     ② fileread()/filewrite()文件I/O
 *     ③ fileclose()关闭文件
 *     ④ 文件偏移量管理
 *   - 文件表大小：NFILE (通常100个)
 * 
 * 【验收要点7】超级块和磁盘布局
 *   - 位置：kernel/fs/fs.c -> fs_init()
 *   - 说明：文件系统元数据
 *   - 验收：
 *     ① 超级块：总块数、日志块数、inode数
 *     ② 磁盘布局：boot | super | log | inodes | bitmap | data
 *     ③ 位图管理：balloc()/bfree()分配/释放数据块
 *   - 工具：mkfs.c生成文件系统镜像
 * 
 * 【测试流程】
 *   virtio_disk_init() -> bio_init() -> fs_init() -> log_init() -> test_fs
 * 
 * 【实验目标】
 *   ✓ 理解Unix文件系统设计
 *   ✓ 掌握日志式文件系统原理
 *   ✓ 实现完整的文件I/O路径
 *   ✓ 理解崩溃一致性保证
 * 
 * 【项目完成】所有实验完成，具备完整OS功能
 *═══════════════════════════════════════════════════════════════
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

// 外部声明
// extern struct superblock sb;  // 定义在 fs.c 中

// /**
//  * 测试文件系统基本功能
//  */
// void test_fs_basic(void) {
//     struct inode *root;
//     struct dirent de;
//     int off;
    
//     printf("[TEST] 读取根目录 (inode 1)...\n");
    
//     获取根目录的inode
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
    
//     读取根目录项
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
//     初始化UART，确保可以输出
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
    
//     初始化物理内存管理器
//     printf("[阶段1] 初始化物理内存管理器...\n");
//     pmm_init();
//     printf("\n");
    
//     ═══【验收检查点2】VirtIO磁盘驱动═══
//     下一步验收位置：kernel/driver/virtio_disk.c -> virtio_disk_init()
//     printf("[阶段2] 初始化VirtIO磁盘驱动...\n");
//     virtio_disk_init();  // → 转到 kernel/driver/virtio_disk.c
//     printf("\n");
    
//     ═══【验收检查点3】块缓存层═══
//     下一步验收位置：kernel/fs/bio.c -> bio_init()
//     printf("[阶段3] 初始化块缓存...\n");
//     bio_init();  // → 转到 kernel/fs/bio.c
//     printf("\n");
    
//     ═══【验收检查点4】文件描述符表═══
//     下一步验收位置：kernel/fs/file.c -> file_init()
//     printf("[阶段4] 初始化文件表...\n");
//     file_init();  // → 转到 kernel/fs/file.c
//     printf("\n");
    
//     ═══【验收检查点5】文件系统核心层═══
//     下一步验收位置：kernel/fs/fs.c -> fs_init()
//     printf("[阶段5] 读取超级块...\n");
//     fs_init(1);  // 设备号1 → 转到 kernel/fs/fs.c
//     printf("\n");
    
//     ═══【验收检查点6】日志系统(WAL)═══
//     下一步验收位置：kernel/fs/log.c -> log_init()
//     printf("[阶段6] 初始化日志系统...\n");
//     log_init(1, &sb);  // → 转到 kernel/fs/log.c
//     printf("\n");
    
//     ═══【验收检查点7】文件系统综合测试═══
//     下一步验收位置：kernel/test/test_fs.c
//     测试内容：创建文件、读写、目录操作等
//     printf("[阶段7] 运行文件系统综合测试...\n");
//     run_all_fs_tests();  // → 转到 kernel/test/test_fs.c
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
    
//     保持系统运行
//     printf("系统继续运行，按Ctrl-A X退出QEMU...\n");
//     printf("\n");
    
//     while(1) {
//         asm volatile("wfi");
//     }
    
//     return 0;
// }