#
# timervec.S - 机器模式时钟中断向量
# 
# 在RISC-V中，时钟中断首先在机器模式触发，
# 然后通过设置软件中断位委托给监督模式处理
#

.section .text
.align 4
.global timervec
timervec:
    # 机器模式时钟中断处理
    # 这个向量在机器模式运行，需要非常小心
    
    # 保存寄存器（使用mscratch）
    csrrw a0, mscratch, a0
    sd a1, 0(a0)
    sd a2, 8(a0)
    sd a3, 16(a0)
    
    # 触发监督模式软件中断
    # 通过设置sip.SSIP位
    li a1, 2
    csrw sip, a1
    
    # 恢复寄存器
    ld a3, 16(a0)
    ld a2, 8(a0)
    ld a1, 0(a0)
    csrrw a0, mscratch, a0
    
    mret

# 机器模式scratch空间（用于保存临时寄存器）
.section .data
.align 4
.global timervec_scratch
timervec_scratch:
    .dword 0
    .dword 0
    .dword 0
    .dword 0
