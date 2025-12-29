.section .text
.globl initcode
.globl initcode_end

# initcode - 简单的用户态测试程序
# 功能：
#   1. 多次调用 getpid() 系统调用
#   2. 多次调用 uptime() 系统调用  
#   3. 调用 exit(0) 结束进程
#
# 这样可以在 make qemu 的输出中看到 USERTRAP/SYSCALL 调试信息，
# 证明是真正的用户态程序在发起系统调用。

initcode:
    # 第1次调用 getpid()
    li a7, 11               # SYS_getpid
    ecall

    # 第1次调用 uptime()
    li a7, 14               # SYS_uptime
    ecall

    # 第2次调用 getpid()
    li a7, 11               # SYS_getpid
    ecall

    # 第2次调用 uptime()
    li a7, 14               # SYS_uptime
    ecall

    # 第3次调用 getpid()
    li a7, 11               # SYS_getpid
    ecall

    # 第3次调用 uptime()
    li a7, 14               # SYS_uptime
    ecall

    # 调用 exit(0): a0 = 0, a7 = SYS_exit
    li a0, 0                # exit status = 0
    li a7, 2                # SYS_exit
    ecall

initcode_end:
