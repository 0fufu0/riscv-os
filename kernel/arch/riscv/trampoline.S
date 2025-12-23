# trampoline.S - 用户态/内核态切换的桥梁代码
# 这段代码会被同时映射到用户页表和内核页表的固定位置

.section .text.trampoline
.globl trampoline
.align 4
trampoline:

# 用户态陷入内核态的入口点
.globl uservec
uservec:
    # uservec位于用户页表和内核页表中
    # 此时：
    #   - sscratch指向当前进程的trapframe
    #   - 用户页表仍然有效
    
    # 交换a0和sscratch，现在a0指向trapframe
    csrrw a0, sscratch, a0
    
    # 保存用户寄存器到trapframe
    sd ra, 40(a0)
    sd sp, 48(a0)
    sd gp, 56(a0)
    sd tp, 64(a0)
    sd t0, 72(a0)
    sd t1, 80(a0)
    sd t2, 88(a0)
    sd s0, 96(a0)
    sd s1, 104(a0)
    sd a1, 120(a0)
    sd a2, 128(a0)
    sd a3, 136(a0)
    sd a4, 144(a0)
    sd a5, 152(a0)
    sd a6, 160(a0)
    sd a7, 168(a0)
    sd s2, 176(a0)
    sd s3, 184(a0)
    sd s4, 192(a0)
    sd s5, 200(a0)
    sd s6, 208(a0)
    sd s7, 216(a0)
    sd s8, 224(a0)
    sd s9, 232(a0)
    sd s10, 240(a0)
    sd s11, 248(a0)
    sd t3, 256(a0)
    sd t4, 264(a0)
    sd t5, 272(a0)
    sd t6, 280(a0)
    
    # 保存用户a0 (从sscratch获取)
    csrr t0, sscratch
    sd t0, 112(a0)
    
    # 加载内核栈指针
    ld sp, 8(a0)
    
    # 加载内核页表地址
    ld t1, 0(a0)
    
    # 加载usertrap函数地址
    ld t0, 16(a0)
    
    # 加载hartid (当前CPU ID)
    ld tp, 32(a0)
    
    # 切换到内核页表
    csrw satp, t1
    sfence.vma zero, zero
    
    # 跳转到usertrap
    jr t0


# 从内核态返回用户态
.globl userret
userret:
    # a0: TRAPFRAME地址
    # a1: 用户页表物理地址
    
    # 切换到用户页表
    # 注意：trampoline页在两个页表中都映射到同一位置
    sfence.vma zero, zero
    csrw satp, a1
    sfence.vma zero, zero
    
    # 从trapframe恢复用户寄存器
    ld ra, 40(a0)
    ld sp, 48(a0)
    ld gp, 56(a0)
    ld tp, 64(a0)
    ld t0, 72(a0)
    ld t1, 80(a0)
    ld t2, 88(a0)
    ld s0, 96(a0)
    ld s1, 104(a0)
    ld a1, 120(a0)
    ld a2, 128(a0)
    ld a3, 136(a0)
    ld a4, 144(a0)
    ld a5, 152(a0)
    ld a6, 160(a0)
    ld a7, 168(a0)
    ld s2, 176(a0)
    ld s3, 184(a0)
    ld s4, 192(a0)
    ld s5, 200(a0)
    ld s6, 208(a0)
    ld s7, 216(a0)
    ld s8, 224(a0)
    ld s9, 232(a0)
    ld s10, 240(a0)
    ld s11, 248(a0)
    ld t3, 256(a0)
    ld t4, 264(a0)
    ld t5, 272(a0)
    ld t6, 280(a0)
    
    # 最后恢复a0
    ld a0, 112(a0)
    
    # 返回用户态
    sret

.globl trampoline_end
trampoline_end:
