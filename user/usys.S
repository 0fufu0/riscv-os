# 用户态系统调用封装
# 每个系统调用都将调用号放入a7寄存器，然后执行ecall指令

#include "kernel/include/syscall.h"

.text

# 系统调用宏定义
# 生成一个系统调用桩函数
.macro SYSCALL name, number
.global \name
\name:
    li a7, \number
    ecall
    ret
.endm

# 进程控制系统调用
SYSCALL fork, SYS_fork
SYSCALL exit, SYS_exit
SYSCALL wait, SYS_wait
SYSCALL pipe, SYS_pipe
SYSCALL kill, SYS_kill
SYSCALL exec, SYS_exec
SYSCALL getpid, SYS_getpid
SYSCALL sleep, SYS_sleep
SYSCALL uptime, SYS_uptime

# 文件系统调用
SYSCALL open, SYS_open
SYSCALL read, SYS_read
SYSCALL write, SYS_write
SYSCALL close, SYS_close
SYSCALL fstat, SYS_fstat
SYSCALL link, SYS_link
SYSCALL unlink, SYS_unlink
SYSCALL mknod, SYS_mknod
SYSCALL mkdir, SYS_mkdir
SYSCALL chdir, SYS_chdir
SYSCALL dup, SYS_dup

# 内存管理系统调用
SYSCALL sbrk, SYS_sbrk
