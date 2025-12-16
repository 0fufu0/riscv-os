#
# kernelvec.S - 内核态中断向量
# 
# 本文件实现内核态中断/异常的上下文保存和恢复
#

.section .text
.align 4
.global kernelvec
kernelvec:
    # 保存所有寄存器到栈上
    # 按照RISC-V calling convention保存
    
    # 为上下文分配栈空间（34个寄存器 * 8字节 = 272字节）
    addi sp, sp, -272
    
    # 保存所有通用寄存器（除了x0和sp）
    sd ra, 0(sp)
    sd gp, 8(sp)
    sd tp, 16(sp)
    sd t0, 24(sp)
    sd t1, 32(sp)
    sd t2, 40(sp)
    sd s0, 48(sp)
    sd s1, 56(sp)
    sd a0, 64(sp)
    sd a1, 72(sp)
    sd a2, 80(sp)
    sd a3, 88(sp)
    sd a4, 96(sp)
    sd a5, 104(sp)
    sd a6, 112(sp)
    sd a7, 120(sp)
    sd s2, 128(sp)
    sd s3, 136(sp)
    sd s4, 144(sp)
    sd s5, 152(sp)
    sd s6, 160(sp)
    sd s7, 168(sp)
    sd s8, 176(sp)
    sd s9, 184(sp)
    sd s10, 192(sp)
    sd s11, 200(sp)
    sd t3, 208(sp)
    sd t4, 216(sp)
    sd t5, 224(sp)
    sd t6, 232(sp)
    
    # 保存重要的CSR寄存器
    csrr t0, sepc
    sd t0, 240(sp)
    
    csrr t0, sstatus
    sd t0, 248(sp)
    
    csrr t0, scause
    sd t0, 256(sp)
    
    csrr t0, stval
    sd t0, 264(sp)
    
    # 调用C语言中断处理函数
    call kerneltrap
    
    # 恢复CSR寄存器
    ld t0, 240(sp)
    csrw sepc, t0
    
    ld t0, 248(sp)
    csrw sstatus, t0
    
    # 恢复所有通用寄存器
    ld ra, 0(sp)
    ld gp, 8(sp)
    ld tp, 16(sp)
    ld t0, 24(sp)
    ld t1, 32(sp)
    ld t2, 40(sp)
    ld s0, 48(sp)
    ld s1, 56(sp)
    ld a0, 64(sp)
    ld a1, 72(sp)
    ld a2, 80(sp)
    ld a3, 88(sp)
    ld a4, 96(sp)
    ld a5, 104(sp)
    ld a6, 112(sp)
    ld a7, 120(sp)
    ld s2, 128(sp)
    ld s3, 136(sp)
    ld s4, 144(sp)
    ld s5, 152(sp)
    ld s6, 160(sp)
    ld s7, 168(sp)
    ld s8, 176(sp)
    ld s9, 184(sp)
    ld s10, 192(sp)
    ld s11, 200(sp)
    ld t3, 208(sp)
    ld t4, 216(sp)
    ld t5, 224(sp)
    ld t6, 232(sp)
    
    # 释放栈空间
    addi sp, sp, 272
    
    # 返回到被中断的代码
    sret
