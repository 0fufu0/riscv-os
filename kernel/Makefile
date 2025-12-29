# 工具链配置 - 使用 riscv64-unknown-elf- 前缀
CROSS_COMPILE ?= riscv64-unknown-elf-
CC := $(CROSS_COMPILE)gcc
LD := $(CROSS_COMPILE)ld
OBJCOPY := $(CROSS_COMPILE)objcopy
OBJDUMP := $(CROSS_COMPILE)objdump

# 目标文件名
KERNEL_ELF = kernel.elf
KERNEL_BIN = kernel.bin

# ===================== 用户程序配置 =====================
# 用户程序源文件
USER_DIR = ../user
USER_SRCS = $(USER_DIR)/hello.c \
            $(USER_DIR)/init.c \
            $(USER_DIR)/ulib.c \
            $(USER_DIR)/umain.c \
            $(USER_DIR)/printf.c \
            $(USER_DIR)/usys.S

# 用户程序编译选项
USER_CFLAGS = -march=rv64imafdc -mabi=lp64d -mcmodel=medany
USER_CFLAGS += -Wall -Wextra -O2 -fno-omit-frame-pointer -ggdb
USER_CFLAGS += -ffreestanding -nostdlib -fno-pic -fno-stack-protector
USER_CFLAGS += -I$(USER_DIR) -MD

USER_LDFLAGS = -z max-page-size=4096 -nostdlib -static

# 用户程序目标
USER_PROGS = _hello _init

# 用户程序对象文件
USER_OBJS_hello = $(USER_DIR)/hello.o $(USER_DIR)/ulib.o $(USER_DIR)/umain.o $(USER_DIR)/printf.o $(USER_DIR)/usys.o
USER_OBJS_init = $(USER_DIR)/init.o $(USER_DIR)/ulib.o $(USER_DIR)/umain.o $(USER_DIR)/printf.o $(USER_DIR)/usys.o

# ===================== 关键修改1：适配模块化源文件路径 =====================
# 按子目录分类列出所有源文件（对应模块化后的目录结构）
SRCS = \
  arch/riscv/entry.S \
  arch/riscv/kernelvec.S \
  arch/riscv/trampoline.S \
  core/start.c \
  core/trap.c \
  core/timer.c \
  core/sbi.c \
  core/syscall.c \
  core/sysproc.c \
  core/sysfile.c \
  core/sys_write_fix.c \
  core/sysmem.c \
  driver/uart.c \
  driver/console.c \
  driver/virtio_disk.c \
  lib/printf.c \
  lib/ansi.c \
  lib/string.c \
  lib/number.c \
  mm/vm.c \
  mm/kvm.c \
  mm/pmm.c \
  sync/spinlock.c \
  sync/sem.c \
  proc/swtch.S \
  proc/proc.c \
  proc/sched.c \
  proc/initcode.S \
  fs/bio.c \
  fs/log.c \
  fs/fs.c \
  fs/file.c \
  test/test_trap.c \
  test/test_proc.c \
  test/test_proc_advanced.c \
  test/test_syscall.c \
  test/test_syscall_advanced.c \
  test/test_fs.c \
  test/test_mem.c \
  test/test_address.c \
  test/test_vm.c
  # RISC-V架构相关：启动汇编
  # 内核核心：启动逻辑
  # 驱动模块：串口
  # 驱动模块：控制台
  # 工具库：打印
  # 工具库：ANSI终端
  # 工具库：字符串
  # 工具库：数值处理
  # 内存管理：虚拟内存
  # 内存管理：内核虚拟内存
  # 内存管理：物理内存
  # 同步模块：自旋锁
  # 测试模块：内存测试
  # 测试模块：地址测试
  # 测试模块：虚拟内存测试
# 生成目标文件列表（自动将 .c/.S 转为对应路径的 .o 文件）
OBJS = $(SRCS:.c=.o)
OBJS := $(OBJS:.S=.o)

# ===================== 关键修改2：调整头文件包含路径 =====================
# 编译和链接标志
CFLAGS += -march=rv64imafdc -mabi=lp64d -mcmodel=medany
CFLAGS += -Wall -Wextra -O2 -fno-omit-frame-pointer -ggdb
CFLAGS += -ffreestanding -nostdlib -fno-pic -fno-stack-protector
# 核心修改：将 -I. 改为 -Iinclude（头文件统一到include目录）
CFLAGS += -Iinclude -MD

LDFLAGS += -z max-page-size=4096 -nostdlib -static

# 默认目标
all: $(KERNEL_ELF) $(KERNEL_BIN)

# 链接内核，使用 kernel.ld 链接脚本
$(KERNEL_ELF): $(OBJS) kernel.ld
	$(LD) $(LDFLAGS) -T kernel.ld -o $@ $(OBJS)
	@echo ">> OBJDUMP 生成内核反汇编代码 kernel.asm..."
	$(OBJDUMP) -S $@ > kernel.asm
	@echo ">> NM 生成内核符号表 kernel.sym..."
	$(CROSS_COMPILE)nm $@ | sort > kernel.sym

# 生成原始的二进制镜像（有时用于直接加载）
$(KERNEL_BIN): $(KERNEL_ELF)
	$(OBJCOPY) -S -O binary $< $@

# ===================== 用户程序编译规则 =====================
# 编译用户C文件
$(USER_DIR)/%.o: $(USER_DIR)/%.c
	$(CC) $(USER_CFLAGS) -c -o $@ $<

# 编译用户汇编文件
$(USER_DIR)/%.o: $(USER_DIR)/%.S
	$(CC) $(USER_CFLAGS) -c -o $@ $<

# 链接hello用户程序
_hello: $(USER_OBJS_hello) $(USER_DIR)/user.ld
	$(LD) $(USER_LDFLAGS) -T $(USER_DIR)/user.ld -o $@ $(USER_OBJS_hello)
	$(OBJDUMP) -S $@ > hello.asm
	$(OBJCOPY) -S -O binary $@ hello.bin

# 链接init用户程序
_init: $(USER_OBJS_init) $(USER_DIR)/user.ld
	$(LD) $(USER_LDFLAGS) -T $(USER_DIR)/user.ld -o $@ $(USER_OBJS_init)
	$(OBJDUMP) -S $@ > init.asm
	$(OBJCOPY) -S -O binary $@ init.bin

# ===================== 关键修改3：适配子目录的编译规则 =====================
# 编译 C 源文件（支持子目录，比如 core/start.c → core/start.o）
%.o: %.c
	@mkdir -p $(dir $@)  # 自动创建目标文件所在的子目录（防止目录不存在报错）
	$(CC) $(CFLAGS) -c -o $@ $<

# 编译汇编源文件（支持子目录，比如 arch/riscv/entry.S → arch/riscv/entry.o）
%.o: %.S
	@mkdir -p $(dir $@)  # 自动创建目标文件所在的子目录
	$(CC) $(CFLAGS) -c -o $@ $<

# ===================== 关键修改4：包含所有子目录的依赖文件 =====================
# 包含自动生成的依赖文件（子目录的 .d 文件也会被包含）
-include $(OBJS:.o=.d)

# 启动 QEMU 模拟器
QEMU = qemu-system-riscv64
QEMUOPTS = -machine virt -kernel $(KERNEL_ELF) -m 128M -smp 1 -nographic \
           -drive file=fs.img,if=none,format=raw,id=x0 \
           -device virtio-blk-device,drive=x0,bus=virtio-mmio-bus.0 \
           -global virtio-mmio.force-legacy=false

qemu: $(KERNEL_ELF)
	$(QEMU) $(QEMUOPTS)

# ===================== 修复原有笔误：$(kernel) → $(KERNEL_ELF) =====================
qemu-gdb: $(KERNEL_ELF)
	qemu-system-riscv64 -machine virt -bios none -kernel kernel.elf -m 128M -smp 1 -nographic -s -S

# 支持调试的 QEMU 启动选项
QEMUOPTS_DEBUG = $(QEMUOPTS) -s -S
qemu-debug: $(KERNEL_ELF)
	$(QEMU) $(QEMUOPTS_DEBUG)

# ===================== 关键修改5：清理子目录的构建产物 =====================
# 清理构建产物（包含所有子目录的 .o/.d 文件）
clean:
	rm -f $(KERNEL_ELF) $(KERNEL_BIN) kernel.asm kernel.sym
	rm -f $(USER_PROGS) _hello _init hello.bin init.bin hello.asm init.asm
	rm -rf arch/riscv/*.o arch/riscv/*.d  # 清理架构模块产物
	rm -rf core/*.o core/*.d              # 清理核心模块产物
	rm -rf driver/*.o driver/*.d          # 清理驱动模块产物
	rm -rf lib/*.o lib/*.d                # 清理工具库产物
	rm -rf mm/*.o mm/*.d                  # 清理内存管理模块产物
	rm -rf sync/*.o sync/*.d              # 清理同步模块产物
	rm -rf proc/*.o proc/*.d              # 清理进程管理模块产物
	rm -rf fs/*.o fs/*.d                  # 清理文件系统模块产物
	rm -rf test/*.o test/*.d              # 清理测试模块产物
	rm -rf $(USER_DIR)/*.o $(USER_DIR)/*.d  # 清理用户程序产物

.PHONY: all clean qemu qemu-debug