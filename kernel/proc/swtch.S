# 上下文切换函数
# void swtch(struct context *old, struct context *new)
#
# 功能：保存当前上下文到old，从new恢复上下文
# 
# 参数：
#   a0: old context指针
#   a1: new context指针
#
# 根据RISC-V调用约定，被调用者需要保存的寄存器：
#   ra, sp, s0-s11
# 调用者保存的寄存器(a0-a7, t0-t6)由调用者在调用前保存

.section .text
.globl swtch
swtch:
    # 保存当前上下文到old (a0指向的结构体)
    sd ra, 0(a0)      # 保存返回地址
    sd sp, 8(a0)      # 保存栈指针
    sd s0, 16(a0)     # 保存s0
    sd s1, 24(a0)     # 保存s1
    sd s2, 32(a0)     # 保存s2
    sd s3, 40(a0)     # 保存s3
    sd s4, 48(a0)     # 保存s4
    sd s5, 56(a0)     # 保存s5
    sd s6, 64(a0)     # 保存s6
    sd s7, 72(a0)     # 保存s7
    sd s8, 80(a0)     # 保存s8
    sd s9, 88(a0)     # 保存s9
    sd s10, 96(a0)    # 保存s10
    sd s11, 104(a0)   # 保存s11

    # 从new恢复上下文 (a1指向的结构体)
    ld ra, 0(a1)      # 恢复返回地址
    ld sp, 8(a1)      # 恢复栈指针
    ld s0, 16(a1)     # 恢复s0
    ld s1, 24(a1)     # 恢复s1
    ld s2, 32(a1)     # 恢复s2
    ld s3, 40(a1)     # 恢复s3
    ld s4, 48(a1)     # 恢复s4
    ld s5, 56(a1)     # 恢复s5
    ld s6, 64(a1)     # 恢复s6
    ld s7, 72(a1)     # 恢复s7
    ld s8, 80(a1)     # 恢复s8
    ld s9, 88(a1)     # 恢复s9
    ld s10, 96(a1)    # 恢复s10
    ld s11, 104(a1)   # 恢复s11

    ret               # 返回到new context的ra地址
