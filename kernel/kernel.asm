
kernel.elf:     file format elf64-littleriscv


Disassembly of section .text:

0000000080200000 <_entry>:
.section .text
.global _entry
_entry:
    # 1. 设置栈指针
    la sp, stack_top        # stack_top在链接脚本中定义
    80200000:	00003117          	auipc	sp,0x3
    80200004:	00010113          	mv	sp,sp

    # 2. 调试：输出'S'（启动标记）
    li t0, 0x10000000       # UART基地址
    80200008:	100002b7          	lui	t0,0x10000
    li t1, 'S'
    8020000c:	05300313          	li	t1,83
    sb t1, 0(t0)
    80200010:	00628023          	sb	t1,0(t0) # 10000000 <_entry-0x70200000>

    # 3. 清零BSS段
    la a0, _bss_start       # BSS起始地址（链接脚本定义）
    80200014:	00001517          	auipc	a0,0x1
    80200018:	00050513          	mv	a0,a0
    la a1, _end             # BSS结束地址
    8020001c:	00001597          	auipc	a1,0x1
    80200020:	ff858593          	add	a1,a1,-8 # 80201014 <_bss_start>
    j bss_zero_loop
    80200024:	a009                	j	80200026 <bss_zero_loop>

0000000080200026 <bss_zero_loop>:
bss_zero_loop:
    bge a0, a1, bss_done    # 若a0 >= a1，跳转至bss_done
    80200026:	00b55663          	bge	a0,a1,80200032 <bss_done>
    sd zero, 0(a0)          # 写0至当前地址
    8020002a:	00053023          	sd	zero,0(a0) # 80201014 <_bss_start>
    addi a0, a0, 8          # 地址递增8字节
    8020002e:	0521                	add	a0,a0,8
    j bss_zero_loop
    80200030:	bfdd                	j	80200026 <bss_zero_loop>

0000000080200032 <bss_done>:
bss_done:

    # 4. 调试：输出'P'（栈设置完成）
    li t1, 'P'
    80200032:	05000313          	li	t1,80
    sb t1, 0(t0)
    80200036:	00628023          	sb	t1,0(t0)

    # 5. 跳转至C主函数
    call start
    8020003a:	01a000ef          	jal	80200054 <start>

000000008020003e <spin>:
spin:
    j spin                  # 主函数返回则死循环
    8020003e:	a001                	j	8020003e <spin>

0000000080200040 <hello_world>:
extern void uart_puts(char *s);

void hello_world() {
    80200040:	1141                	add	sp,sp,-16 # 80202ff0 <stack_bottom+0xff0>
    80200042:	e422                	sd	s0,8(sp)
    80200044:	0800                	add	s0,sp,16
    uart_puts("Hello, Minimal OS!\n");
}
    80200046:	6422                	ld	s0,8(sp)
    uart_puts("Hello, Minimal OS!\n");
    80200048:	00001517          	auipc	a0,0x1
    8020004c:	fb850513          	add	a0,a0,-72 # 80201000 <_etext>
}
    80200050:	0141                	add	sp,sp,16
    uart_puts("Hello, Minimal OS!\n");
    80200052:	a81d                	j	80200088 <uart_puts>

0000000080200054 <start>:

void start() {
    80200054:	1141                	add	sp,sp,-16
    80200056:	e022                	sd	s0,0(sp)
    80200058:	e406                	sd	ra,8(sp)
    8020005a:	0800                	add	s0,sp,16
    uart_puts("Hello, Minimal OS!\n");
    8020005c:	00001517          	auipc	a0,0x1
    80200060:	fa450513          	add	a0,a0,-92 # 80201000 <_etext>
    80200064:	024000ef          	jal	80200088 <uart_puts>
    // 硬件初始化（此处仅需串口）
    // 跳转至用户程序前执行
    hello_world();
    while (1) {} // 死循环防止重启
    80200068:	a001                	j	80200068 <start+0x14>

000000008020006a <uart_putc>:
#define UART_BASE 0x10000000
#define LSR_THRE (1 << 5)   // 发送保持寄存器空标志

void uart_putc(char c) {
    8020006a:	1141                	add	sp,sp,-16
    8020006c:	e422                	sd	s0,8(sp)
    8020006e:	0800                	add	s0,sp,16
    volatile char *lsr = (volatile char *)(UART_BASE + 5);
    volatile char *thr = (volatile char *)UART_BASE;
    while ((*lsr & LSR_THRE) == 0); // 等待发送缓冲区空闲
    80200070:	10000737          	lui	a4,0x10000
    80200074:	00574783          	lbu	a5,5(a4) # 10000005 <_entry-0x701ffffb>
    80200078:	0207f793          	and	a5,a5,32
    8020007c:	dfe5                	beqz	a5,80200074 <uart_putc+0xa>
    *thr = c;               // 写入字符
    8020007e:	00a70023          	sb	a0,0(a4)
}
    80200082:	6422                	ld	s0,8(sp)
    80200084:	0141                	add	sp,sp,16
    80200086:	8082                	ret

0000000080200088 <uart_puts>:

void uart_puts(char *s) {
    80200088:	1141                	add	sp,sp,-16
    8020008a:	e422                	sd	s0,8(sp)
    8020008c:	0800                	add	s0,sp,16
    while (*s) {
    8020008e:	00054683          	lbu	a3,0(a0)
    80200092:	ce91                	beqz	a3,802000ae <uart_puts+0x26>
    while ((*lsr & LSR_THRE) == 0); // 等待发送缓冲区空闲
    80200094:	10000737          	lui	a4,0x10000
        uart_putc(*s++);    // 逐字符输出
    80200098:	0505                	add	a0,a0,1
    while ((*lsr & LSR_THRE) == 0); // 等待发送缓冲区空闲
    8020009a:	00574783          	lbu	a5,5(a4) # 10000005 <_entry-0x701ffffb>
    8020009e:	0207f793          	and	a5,a5,32
    802000a2:	dfe5                	beqz	a5,8020009a <uart_puts+0x12>
    *thr = c;               // 写入字符
    802000a4:	00d70023          	sb	a3,0(a4)
    while (*s) {
    802000a8:	00054683          	lbu	a3,0(a0)
    802000ac:	f6f5                	bnez	a3,80200098 <uart_puts+0x10>
    }
}
    802000ae:	6422                	ld	s0,8(sp)
    802000b0:	0141                	add	sp,sp,16
    802000b2:	8082                	ret
	...
