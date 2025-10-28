
kernel.elf:     file format elf64-littleriscv


Disassembly of section .text:

0000000080000000 <_start>:
.section .text.start
.global _start
_start:
    # 1. 设置栈指针
    la sp, stack_top        # stack_top在链接脚本中定义
    80000000:	00004117          	auipc	sp,0x4
    80000004:	00010113          	mv	sp,sp

    # 2. 调试：输出'S'（启动标记）
    li t0, 0x10000000       # UART基地址
    80000008:	100002b7          	lui	t0,0x10000
    li t1, 'S'
    8000000c:	05300313          	li	t1,83
    sb t1, 0(t0)
    80000010:	00628023          	sb	t1,0(t0) # 10000000 <_start-0x70000000>

    # 3. 清零BSS段
    la a0, _bss_start       # BSS起始地址（链接脚本定义）
    80000014:	00002517          	auipc	a0,0x2
    80000018:	64c50513          	add	a0,a0,1612 # 80002660 <pmm>
    la a1, _end             # BSS结束地址
    8000001c:	00002597          	auipc	a1,0x2
    80000020:	67458593          	add	a1,a1,1652 # 80002690 <_end>
    j bss_zero_loop
    80000024:	a009                	j	80000026 <bss_zero_loop>

0000000080000026 <bss_zero_loop>:
bss_zero_loop:
    bge a0, a1, bss_done    # 若a0 >= a1，跳转至bss_done
    80000026:	00b55663          	bge	a0,a1,80000032 <bss_done>
    sd zero, 0(a0)          # 写0至当前地址
    8000002a:	00053023          	sd	zero,0(a0)
    addi a0, a0, 8          # 地址递增8字节
    8000002e:	0521                	add	a0,a0,8
    j bss_zero_loop
    80000030:	bfdd                	j	80000026 <bss_zero_loop>

0000000080000032 <bss_done>:
bss_done:

    # 4. 调试：输出'P'（栈设置完成）
    li t1, 'P'
    80000032:	05000313          	li	t1,80
    sb t1, 0(t0)
    80000036:	00628023          	sb	t1,0(t0)

    # 5. 跳转至C主函数
    #  实验一：call start
    # 实验二
    call main
    8000003a:	006000ef          	jal	80000040 <main>

000000008000003e <spin>:
spin:
    j spin                  # 主函数返回则死循环
    8000003e:	a001                	j	8000003e <spin>

0000000080000040 <main>:
#include "ansi.h"
#include "pmm.h"
#include "test_mem.h"

int main(void)
{
    80000040:	1141                	add	sp,sp,-16 # 80003ff0 <stack_bottom+0xff0>
    80000042:	e406                	sd	ra,8(sp)
    80000044:	e022                	sd	s0,0(sp)
    80000046:	0800                	add	s0,sp,16
    // 早期初始化
    uart_init();     // 串口初始化
    80000048:	042000ef          	jal	8000008a <uart_init>
    printf("=== Kernel Starting ===\n");
    8000004c:	00002517          	auipc	a0,0x2
    80000050:	fb450513          	add	a0,a0,-76 # 80002000 <_etext>
    80000054:	382000ef          	jal	800003d6 <printf>
    pmm_init();     // 物理内存管理器初始化
    80000058:	044010ef          	jal	8000109c <pmm_init>
    printf("=== PMM Initialized ===\n"); 
    8000005c:	00002517          	auipc	a0,0x2
    80000060:	fc450513          	add	a0,a0,-60 # 80002020 <_etext+0x20>
    80000064:	372000ef          	jal	800003d6 <printf>
    
    // 运行测试
    test_physical_memory();
    80000068:	409000ef          	jal	80000c70 <test_physical_memory>
    test_pagetable(); 
    8000006c:	4bd000ef          	jal	80000d28 <test_pagetable>
    test_virtual_memory();
    80000070:	5a9000ef          	jal	80000e18 <test_virtual_memory>
    
    printf("All memory management tests passed!\n");
    80000074:	00002517          	auipc	a0,0x2
    80000078:	fcc50513          	add	a0,a0,-52 # 80002040 <_etext+0x40>
    8000007c:	35a000ef          	jal	800003d6 <printf>
    
    // 进入主循环
    for(;;) {
        asm volatile("wfi"); // 等待中断
    80000080:	10500073          	wfi
    80000084:	10500073          	wfi
    for(;;) {
    80000088:	bfe5                	j	80000080 <main+0x40>

000000008000008a <uart_init>:
#define UART_LSR_RX_READY (1 << 0)   // 数据就绪
#define UART_LSR_TX_EMPTY (1 << 5)   // 发送器空
#define UART_LSR_TX_IDLE  (1 << 6)   // 发送器空闲

// 初始化UART
void uart_init(void) {
    8000008a:	1141                	add	sp,sp,-16
    8000008c:	e422                	sd	s0,8(sp)
    8000008e:	0800                	add	s0,sp,16
    // 禁用中断
    *UART_REG(UART_IER) = 0x00;
    80000090:	100007b7          	lui	a5,0x10000
    80000094:	000780a3          	sb	zero,1(a5) # 10000001 <_start-0x6fffffff>
    
    // 设置波特率 (115200)
    *UART_REG(UART_LCR) = 0x80;  // 启用DLAB
    80000098:	f8000713          	li	a4,-128
    8000009c:	00e781a3          	sb	a4,3(a5)
    *UART_REG(UART_THR) = 0x01;  // 分频低字节
    800000a0:	4705                	li	a4,1
    800000a2:	00e78023          	sb	a4,0(a5)
    *UART_REG(UART_IER) = 0x00;  // 分频高字节
    800000a6:	000780a3          	sb	zero,1(a5)
    
    // 8N1格式，禁用DLAB
    *UART_REG(UART_LCR) = 0x03;
    800000aa:	468d                	li	a3,3
    800000ac:	00d781a3          	sb	a3,3(a5)
    
    // 启用FIFO，清除它们，设置14字节阈值
    *UART_REG(UART_FCR) = 0xC7;
    800000b0:	fc700693          	li	a3,-57
    800000b4:	00d78123          	sb	a3,2(a5)
    
    // 启用中断
    *UART_REG(UART_IER) = 0x01;
    800000b8:	00e780a3          	sb	a4,1(a5)
}
    800000bc:	6422                	ld	s0,8(sp)
    800000be:	0141                	add	sp,sp,16
    800000c0:	8082                	ret

00000000800000c2 <uart_putc>:
static int uart_can_send(void) {
    return *UART_REG(UART_LSR) & UART_LSR_TX_IDLE;
}

// 等待并发送一个字符
void uart_putc(char c) {
    800000c2:	1141                	add	sp,sp,-16
    800000c4:	e422                	sd	s0,8(sp)
    800000c6:	0800                	add	s0,sp,16
    return *UART_REG(UART_LSR) & UART_LSR_TX_IDLE;
    800000c8:	10000737          	lui	a4,0x10000
    
    // 发送字符
    *UART_REG(UART_THR) = c;
    
    // 如果是换行，还需要发送回车
    if (c == '\n') {
    800000cc:	46a9                	li	a3,10
    return *UART_REG(UART_LSR) & UART_LSR_TX_IDLE;
    800000ce:	00574783          	lbu	a5,5(a4) # 10000005 <_start-0x6ffffffb>
    while (!uart_can_send()) {
    800000d2:	0407f793          	and	a5,a5,64
    800000d6:	dfe5                	beqz	a5,800000ce <uart_putc+0xc>
    *UART_REG(UART_THR) = c;
    800000d8:	00a70023          	sb	a0,0(a4)
    if (c == '\n') {
    800000dc:	00d51463          	bne	a0,a3,800000e4 <uart_putc+0x22>
        uart_putc('\r');
    800000e0:	4535                	li	a0,13
    while (!uart_can_send()) {
    800000e2:	b7f5                	j	800000ce <uart_putc+0xc>
    }
}
    800000e4:	6422                	ld	s0,8(sp)
    800000e6:	0141                	add	sp,sp,16
    800000e8:	8082                	ret

00000000800000ea <uart_puts>:

// 批量发送字符串
void uart_puts(const char *str) {
    800000ea:	1141                	add	sp,sp,-16
    800000ec:	e422                	sd	s0,8(sp)
    800000ee:	0800                	add	s0,sp,16
    while (*str) {
    800000f0:	00054683          	lbu	a3,0(a0)
    800000f4:	c685                	beqz	a3,8000011c <uart_puts+0x32>
    800000f6:	85aa                	mv	a1,a0
    return *UART_REG(UART_LSR) & UART_LSR_TX_IDLE;
    800000f8:	10000737          	lui	a4,0x10000
    if (c == '\n') {
    800000fc:	4629                	li	a2,10
        uart_putc(*str++);
    800000fe:	0585                	add	a1,a1,1
    return *UART_REG(UART_LSR) & UART_LSR_TX_IDLE;
    80000100:	00574783          	lbu	a5,5(a4) # 10000005 <_start-0x6ffffffb>
    while (!uart_can_send()) {
    80000104:	0407f793          	and	a5,a5,64
    80000108:	dfe5                	beqz	a5,80000100 <uart_puts+0x16>
    *UART_REG(UART_THR) = c;
    8000010a:	00d70023          	sb	a3,0(a4)
    if (c == '\n') {
    8000010e:	00c69463          	bne	a3,a2,80000116 <uart_puts+0x2c>
        uart_putc('\r');
    80000112:	46b5                	li	a3,13
    while (!uart_can_send()) {
    80000114:	b7f5                	j	80000100 <uart_puts+0x16>
    while (*str) {
    80000116:	0005c683          	lbu	a3,0(a1)
    8000011a:	f2f5                	bnez	a3,800000fe <uart_puts+0x14>
    }
}
    8000011c:	6422                	ld	s0,8(sp)
    8000011e:	0141                	add	sp,sp,16
    80000120:	8082                	ret

0000000080000122 <uart_can_recv>:

// 检查是否有数据可读
int uart_can_recv(void) {
    80000122:	1141                	add	sp,sp,-16
    80000124:	e422                	sd	s0,8(sp)
    80000126:	0800                	add	s0,sp,16
    return *UART_REG(UART_LSR) & UART_LSR_RX_READY;
    80000128:	100007b7          	lui	a5,0x10000
    8000012c:	0057c503          	lbu	a0,5(a5) # 10000005 <_start-0x6ffffffb>
}
    80000130:	6422                	ld	s0,8(sp)
    80000132:	8905                	and	a0,a0,1
    80000134:	0141                	add	sp,sp,16
    80000136:	8082                	ret

0000000080000138 <uart_getc>:

// 读取一个字符
char uart_getc(void) {
    80000138:	1141                	add	sp,sp,-16
    8000013a:	e422                	sd	s0,8(sp)
    8000013c:	0800                	add	s0,sp,16
    return *UART_REG(UART_LSR) & UART_LSR_RX_READY;
    8000013e:	10000737          	lui	a4,0x10000
    80000142:	00574783          	lbu	a5,5(a4) # 10000005 <_start-0x6ffffffb>
    while (!uart_can_recv()) {
    80000146:	8b85                	and	a5,a5,1
    80000148:	dfed                	beqz	a5,80000142 <uart_getc+0xa>
        // 忙等待
    }
    return *UART_REG(UART_RHR);
}
    8000014a:	6422                	ld	s0,8(sp)
    return *UART_REG(UART_RHR);
    8000014c:	00074503          	lbu	a0,0(a4)
}
    80000150:	0141                	add	sp,sp,16
    80000152:	8082                	ret

0000000080000154 <console_putc>:
#include "uart.h"
#include "defs.h"
#include "param.h"

// 简单的控制台输出
void console_putc(char c) {
    80000154:	1141                	add	sp,sp,-16
    80000156:	e422                	sd	s0,8(sp)
    80000158:	0800                	add	s0,sp,16
    uart_putc(c);
}
    8000015a:	6422                	ld	s0,8(sp)
    8000015c:	0141                	add	sp,sp,16
    uart_putc(c);
    8000015e:	b795                	j	800000c2 <uart_putc>

0000000080000160 <console_puts>:

void console_puts(const char *s) {
    80000160:	1141                	add	sp,sp,-16
    80000162:	e422                	sd	s0,8(sp)
    80000164:	0800                	add	s0,sp,16
    uart_puts(s);
}
    80000166:	6422                	ld	s0,8(sp)
    80000168:	0141                	add	sp,sp,16
    uart_puts(s);
    8000016a:	b741                	j	800000ea <uart_puts>

000000008000016c <console_write>:

void console_write(const char *buf, int n) {
    for (int i = 0; i < n; i++) {
    8000016c:	02b05863          	blez	a1,8000019c <console_write+0x30>
void console_write(const char *buf, int n) {
    80000170:	1101                	add	sp,sp,-32
    80000172:	e822                	sd	s0,16(sp)
    80000174:	e426                	sd	s1,8(sp)
    80000176:	e04a                	sd	s2,0(sp)
    80000178:	ec06                	sd	ra,24(sp)
    8000017a:	1000                	add	s0,sp,32
    8000017c:	84aa                	mv	s1,a0
    8000017e:	00b50933          	add	s2,a0,a1
    uart_putc(c);
    80000182:	0004c503          	lbu	a0,0(s1)
    for (int i = 0; i < n; i++) {
    80000186:	0485                	add	s1,s1,1
    uart_putc(c);
    80000188:	f3bff0ef          	jal	800000c2 <uart_putc>
    for (int i = 0; i < n; i++) {
    8000018c:	ff249be3          	bne	s1,s2,80000182 <console_write+0x16>
        console_putc(buf[i]);
    }
}
    80000190:	60e2                	ld	ra,24(sp)
    80000192:	6442                	ld	s0,16(sp)
    80000194:	64a2                	ld	s1,8(sp)
    80000196:	6902                	ld	s2,0(sp)
    80000198:	6105                	add	sp,sp,32
    8000019a:	8082                	ret
    8000019c:	8082                	ret

000000008000019e <console_readline>:

// 读取一行输入（简单的行编辑）
void console_readline(char *buf, int max_len) {
    8000019e:	711d                	add	sp,sp,-96
    800001a0:	e8a2                	sd	s0,80(sp)
    800001a2:	e4a6                	sd	s1,72(sp)
    800001a4:	e0ca                	sd	s2,64(sp)
    800001a6:	fc4e                	sd	s3,56(sp)
    800001a8:	f852                	sd	s4,48(sp)
    800001aa:	f456                	sd	s5,40(sp)
    800001ac:	f05a                	sd	s6,32(sp)
    800001ae:	ec5e                	sd	s7,24(sp)
    800001b0:	e862                	sd	s8,16(sp)
    800001b2:	e466                	sd	s9,8(sp)
    800001b4:	ec86                	sd	ra,88(sp)
    800001b6:	e06a                	sd	s10,0(sp)
    800001b8:	1080                	add	s0,sp,96
    800001ba:	8aaa                	mv	s5,a0
    int pos = 0;
    800001bc:	4481                	li	s1,0
    
    while (1) {
        c = uart_getc();
        
        // 回车键结束输入
        if (c == '\r' || c == '\n') {
    800001be:	4935                	li	s2,13
    800001c0:	49a9                	li	s3,10
            buf[pos] = '\0';
            return;
        }
        
        // 退格键处理
        if (c == '\b' || c == 127) {
    800001c2:	4a21                	li	s4,8
    uart_puts(s);
    800001c4:	00002c17          	auipc	s8,0x2
    800001c8:	ea4c0c13          	add	s8,s8,-348 # 80002068 <_etext+0x68>
        if (c == '\b' || c == 127) {
    800001cc:	07f00b93          	li	s7,127
            }
            continue;
        }
        
        // 普通字符
        if (pos < max_len - 1 && c >= 32 && c <= 126) {
    800001d0:	fff58b1b          	addw	s6,a1,-1
    800001d4:	05e00c93          	li	s9,94
        c = uart_getc();
    800001d8:	f61ff0ef          	jal	80000138 <uart_getc>
        if (c == '\r' || c == '\n') {
    800001dc:	03250d63          	beq	a0,s2,80000216 <console_readline+0x78>
    800001e0:	03350b63          	beq	a0,s3,80000216 <console_readline+0x78>
        if (c == '\b' || c == 127) {
    800001e4:	05450d63          	beq	a0,s4,8000023e <console_readline+0xa0>
    800001e8:	05750b63          	beq	a0,s7,8000023e <console_readline+0xa0>
        if (pos < max_len - 1 && c >= 32 && c <= 126) {
    800001ec:	fe05071b          	addw	a4,a0,-32
    800001f0:	0ff77713          	zext.b	a4,a4
    800001f4:	ff64d2e3          	bge	s1,s6,800001d8 <console_readline+0x3a>
            buf[pos++] = c;
    800001f8:	009a86b3          	add	a3,s5,s1
    800001fc:	00148d1b          	addw	s10,s1,1
        if (pos < max_len - 1 && c >= 32 && c <= 126) {
    80000200:	fcecece3          	bltu	s9,a4,800001d8 <console_readline+0x3a>
            buf[pos++] = c;
    80000204:	00a68023          	sb	a0,0(a3)
    uart_putc(c);
    80000208:	ebbff0ef          	jal	800000c2 <uart_putc>
            buf[pos++] = c;
    8000020c:	84ea                	mv	s1,s10
        c = uart_getc();
    8000020e:	f2bff0ef          	jal	80000138 <uart_getc>
        if (c == '\r' || c == '\n') {
    80000212:	fd2517e3          	bne	a0,s2,800001e0 <console_readline+0x42>
            buf[pos] = '\0';
    80000216:	9aa6                	add	s5,s5,s1
    uart_putc(c);
    80000218:	4529                	li	a0,10
    8000021a:	ea9ff0ef          	jal	800000c2 <uart_putc>
            buf[pos] = '\0';
    8000021e:	000a8023          	sb	zero,0(s5)
            console_putc(c);
        }
    }
}
    80000222:	60e6                	ld	ra,88(sp)
    80000224:	6446                	ld	s0,80(sp)
    80000226:	64a6                	ld	s1,72(sp)
    80000228:	6906                	ld	s2,64(sp)
    8000022a:	79e2                	ld	s3,56(sp)
    8000022c:	7a42                	ld	s4,48(sp)
    8000022e:	7aa2                	ld	s5,40(sp)
    80000230:	7b02                	ld	s6,32(sp)
    80000232:	6be2                	ld	s7,24(sp)
    80000234:	6c42                	ld	s8,16(sp)
    80000236:	6ca2                	ld	s9,8(sp)
    80000238:	6d02                	ld	s10,0(sp)
    8000023a:	6125                	add	sp,sp,96
    8000023c:	8082                	ret
    uart_puts(s);
    8000023e:	8562                	mv	a0,s8
            if (pos > 0) {
    80000240:	dcc1                	beqz	s1,800001d8 <console_readline+0x3a>
                pos--;
    80000242:	34fd                	addw	s1,s1,-1
    uart_puts(s);
    80000244:	ea7ff0ef          	jal	800000ea <uart_puts>
}
    80000248:	bf41                	j	800001d8 <console_readline+0x3a>

000000008000024a <cprintf>:

// 控制台输出（带颜色支持）
void cprintf(const char* fmt, ...) {
    8000024a:	715d                	add	sp,sp,-80
    8000024c:	e422                	sd	s0,8(sp)
    8000024e:	0800                	add	s0,sp,16
    
    // 简化实现示例：
    volatile unsigned int* uart_tx = (unsigned int*)0x10000000; // UART地址
    const char* p = fmt;
    
    while (*p) {
    80000250:	00054303          	lbu	t1,0(a0)
void cprintf(const char* fmt, ...) {
    80000254:	e40c                	sd	a1,8(s0)
    80000256:	e810                	sd	a2,16(s0)
    80000258:	ec14                	sd	a3,24(s0)
    8000025a:	f018                	sd	a4,32(s0)
    8000025c:	f41c                	sd	a5,40(s0)
    8000025e:	03043823          	sd	a6,48(s0)
    80000262:	03143c23          	sd	a7,56(s0)
    while (*p) {
    80000266:	00030c63          	beqz	t1,8000027e <cprintf+0x34>
        *uart_tx = *p++; // 输出字符到UART
    8000026a:	100007b7          	lui	a5,0x10000
    8000026e:	2301                	sext.w	t1,t1
    80000270:	0505                	add	a0,a0,1
    80000272:	0067a023          	sw	t1,0(a5) # 10000000 <_start-0x70000000>
    while (*p) {
    80000276:	00054303          	lbu	t1,0(a0)
    8000027a:	fe031ae3          	bnez	t1,8000026e <cprintf+0x24>
    }
}
    8000027e:	6422                	ld	s0,8(sp)
    80000280:	6161                	add	sp,sp,80
    80000282:	8082                	ret

0000000080000284 <panic>:

// 内核恐慌处理
void panic(const char* s) {
    80000284:	1141                	add	sp,sp,-16
    80000286:	e422                	sd	s0,8(sp)
    80000288:	0800                	add	s0,sp,16
    while (*p) {
    8000028a:	06b00793          	li	a5,107
    const char* p = fmt;
    8000028e:	00002717          	auipc	a4,0x2
    80000292:	de270713          	add	a4,a4,-542 # 80002070 <_etext+0x70>
        *uart_tx = *p++; // 输出字符到UART
    80000296:	100006b7          	lui	a3,0x10000
    8000029a:	2781                	sext.w	a5,a5
    8000029c:	0705                	add	a4,a4,1
    8000029e:	c29c                	sw	a5,0(a3)
    while (*p) {
    800002a0:	00074783          	lbu	a5,0(a4)
    800002a4:	fbfd                	bnez	a5,8000029a <panic+0x16>
    cprintf("kernel panic: %s\n", s);
    
    // 禁用中断并进入无限循环
    asm volatile("csrc sstatus, %0" : : "r"(0x8)); // 清除SIE位
    800002a6:	47a1                	li	a5,8
    800002a8:	1007b073          	csrc	sstatus,a5
    for(;;) {
        asm volatile("wfi"); // 等待中断
    800002ac:	10500073          	wfi
    800002b0:	10500073          	wfi
    for(;;) {
    800002b4:	bfe5                	j	800002ac <panic+0x28>

00000000800002b6 <vprintf>:
void print_int(int num);
void print_uint(unsigned int num, int base, int uppercase);
void print_pointer(uintptr_t ptr);

// 简单的格式化输出实现
int vprintf(const char *fmt, va_list ap) {
    800002b6:	715d                	add	sp,sp,-80
    800002b8:	e0a2                	sd	s0,64(sp)
    800002ba:	f84a                	sd	s2,48(sp)
    800002bc:	e486                	sd	ra,72(sp)
    800002be:	fc26                	sd	s1,56(sp)
    800002c0:	f44e                	sd	s3,40(sp)
    800002c2:	f052                	sd	s4,32(sp)
    800002c4:	ec56                	sd	s5,24(sp)
    800002c6:	e85a                	sd	s6,16(sp)
    800002c8:	e45e                	sd	s7,8(sp)
    800002ca:	e062                	sd	s8,0(sp)
    800002cc:	0880                	add	s0,sp,80
    800002ce:	892a                	mv	s2,a0
    int chars_printed = 0;
    
    for (int i = 0; fmt[i]; i++) {
    800002d0:	00054503          	lbu	a0,0(a0)
    800002d4:	0e050f63          	beqz	a0,800003d2 <vprintf+0x11c>
    800002d8:	84ae                	mv	s1,a1
    800002da:	4b81                	li	s7,0
    int chars_printed = 0;
    800002dc:	4a01                	li	s4,0
        if (fmt[i] == '%') {
    800002de:	02500993          	li	s3,37
            i++;  // 跳过 '%'
            
            switch (fmt[i]) {
    800002e2:	02000b13          	li	s6,32
    800002e6:	00002a97          	auipc	s5,0x2
    800002ea:	daaa8a93          	add	s5,s5,-598 # 80002090 <_etext+0x90>
        if (fmt[i] == '%') {
    800002ee:	03351463          	bne	a0,s3,80000316 <vprintf+0x60>
            i++;  // 跳过 '%'
    800002f2:	2b85                	addw	s7,s7,1
            switch (fmt[i]) {
    800002f4:	01790c33          	add	s8,s2,s7
    800002f8:	000c4783          	lbu	a5,0(s8)
    800002fc:	0d378063          	beq	a5,s3,800003bc <vprintf+0x106>
    80000300:	fa87879b          	addw	a5,a5,-88
    80000304:	0ff7f793          	zext.b	a5,a5
    80000308:	02fb6d63          	bltu	s6,a5,80000342 <vprintf+0x8c>
    8000030c:	078a                	sll	a5,a5,0x2
    8000030e:	97d6                	add	a5,a5,s5
    80000310:	439c                	lw	a5,0(a5)
    80000312:	97d6                	add	a5,a5,s5
    80000314:	8782                	jr	a5
                    chars_printed += 2;
                    break;
                }
            }
        } else {
            console_putc(fmt[i]);
    80000316:	e3fff0ef          	jal	80000154 <console_putc>
            chars_printed++;
    8000031a:	2a05                	addw	s4,s4,1
    for (int i = 0; fmt[i]; i++) {
    8000031c:	2b85                	addw	s7,s7,1
    8000031e:	017907b3          	add	a5,s2,s7
    80000322:	0007c503          	lbu	a0,0(a5)
    80000326:	f561                	bnez	a0,800002ee <vprintf+0x38>
        }
    }
    
    return chars_printed;
}
    80000328:	60a6                	ld	ra,72(sp)
    8000032a:	6406                	ld	s0,64(sp)
    8000032c:	74e2                	ld	s1,56(sp)
    8000032e:	7942                	ld	s2,48(sp)
    80000330:	79a2                	ld	s3,40(sp)
    80000332:	6ae2                	ld	s5,24(sp)
    80000334:	6b42                	ld	s6,16(sp)
    80000336:	6ba2                	ld	s7,8(sp)
    80000338:	6c02                	ld	s8,0(sp)
    8000033a:	8552                	mv	a0,s4
    8000033c:	7a02                	ld	s4,32(sp)
    8000033e:	6161                	add	sp,sp,80
    80000340:	8082                	ret
                    console_putc('%');
    80000342:	02500513          	li	a0,37
    80000346:	e0fff0ef          	jal	80000154 <console_putc>
                    console_putc(fmt[i]);
    8000034a:	000c4503          	lbu	a0,0(s8)
                    chars_printed += 2;
    8000034e:	2a09                	addw	s4,s4,2
                    console_putc(fmt[i]);
    80000350:	e05ff0ef          	jal	80000154 <console_putc>
                    break;
    80000354:	b7e1                	j	8000031c <vprintf+0x66>
                    print_int(num);
    80000356:	4088                	lw	a0,0(s1)
                    int num = va_arg(ap, int);
    80000358:	04a1                	add	s1,s1,8
                    print_int(num);
    8000035a:	294000ef          	jal	800005ee <print_int>
                    break;
    8000035e:	bf7d                	j	8000031c <vprintf+0x66>
                    print_uint(num, 8, 1);
    80000360:	4088                	lw	a0,0(s1)
    80000362:	4605                	li	a2,1
    80000364:	45a1                	li	a1,8
                    unsigned int num = va_arg(ap, unsigned int);
    80000366:	04a1                	add	s1,s1,8
                    print_uint(num, 8, 1);
    80000368:	372000ef          	jal	800006da <print_uint>
                    break;
    8000036c:	bf45                	j	8000031c <vprintf+0x66>
                    console_putc(c);
    8000036e:	0004c503          	lbu	a0,0(s1)
                    chars_printed++;
    80000372:	2a05                	addw	s4,s4,1
                    char c = (char)va_arg(ap, int);
    80000374:	04a1                	add	s1,s1,8
                    console_putc(c);
    80000376:	ddfff0ef          	jal	80000154 <console_putc>
                    break;
    8000037a:	b74d                	j	8000031c <vprintf+0x66>
                    print_uint(num, 16, 1);
    8000037c:	4088                	lw	a0,0(s1)
    8000037e:	4605                	li	a2,1
    80000380:	45c1                	li	a1,16
                    unsigned int num = va_arg(ap, unsigned int);
    80000382:	04a1                	add	s1,s1,8
                    print_uint(num, 16, 1);
    80000384:	356000ef          	jal	800006da <print_uint>
                    break;
    80000388:	bf51                	j	8000031c <vprintf+0x66>
                    print_uint(num, 16, 0);
    8000038a:	4088                	lw	a0,0(s1)
    8000038c:	4601                	li	a2,0
    8000038e:	45c1                	li	a1,16
                    unsigned int num = va_arg(ap, unsigned int);
    80000390:	04a1                	add	s1,s1,8
                    print_uint(num, 16, 0);
    80000392:	348000ef          	jal	800006da <print_uint>
                    break;
    80000396:	b759                	j	8000031c <vprintf+0x66>
                    print_uint(num, 10, 1);
    80000398:	4088                	lw	a0,0(s1)
    8000039a:	4605                	li	a2,1
    8000039c:	45a9                	li	a1,10
                    unsigned int num = va_arg(ap, unsigned int);
    8000039e:	04a1                	add	s1,s1,8
                    print_uint(num, 10, 1);
    800003a0:	33a000ef          	jal	800006da <print_uint>
                    break;
    800003a4:	bfa5                	j	8000031c <vprintf+0x66>
                    char *str = va_arg(ap, char*);
    800003a6:	6088                	ld	a0,0(s1)
    800003a8:	04a1                	add	s1,s1,8
                    if (!str) str = "(null)";
    800003aa:	cd19                	beqz	a0,800003c8 <vprintf+0x112>
                    console_puts(str);
    800003ac:	db5ff0ef          	jal	80000160 <console_puts>
                    break;
    800003b0:	b7b5                	j	8000031c <vprintf+0x66>
                    print_pointer((uintptr_t)ptr);
    800003b2:	4088                	lw	a0,0(s1)
                    void *ptr = va_arg(ap, void*);
    800003b4:	04a1                	add	s1,s1,8
                    print_pointer((uintptr_t)ptr);
    800003b6:	3c0000ef          	jal	80000776 <print_pointer>
                    break;
    800003ba:	b78d                	j	8000031c <vprintf+0x66>
                    console_putc('%');
    800003bc:	02500513          	li	a0,37
    800003c0:	d95ff0ef          	jal	80000154 <console_putc>
                    chars_printed++;
    800003c4:	2a05                	addw	s4,s4,1
                    break;
    800003c6:	bf99                	j	8000031c <vprintf+0x66>
                    if (!str) str = "(null)";
    800003c8:	00002517          	auipc	a0,0x2
    800003cc:	cc050513          	add	a0,a0,-832 # 80002088 <_etext+0x88>
    800003d0:	bff1                	j	800003ac <vprintf+0xf6>
    int chars_printed = 0;
    800003d2:	4a01                	li	s4,0
    800003d4:	bf91                	j	80000328 <vprintf+0x72>

00000000800003d6 <printf>:

int printf(const char *fmt, ...) {
    800003d6:	711d                	add	sp,sp,-96
    800003d8:	e822                	sd	s0,16(sp)
    800003da:	ec06                	sd	ra,24(sp)
    800003dc:	1000                	add	s0,sp,32
    va_list ap;
    va_start(ap, fmt);
    800003de:	00840313          	add	t1,s0,8
int printf(const char *fmt, ...) {
    800003e2:	e40c                	sd	a1,8(s0)
    800003e4:	e810                	sd	a2,16(s0)
    800003e6:	ec14                	sd	a3,24(s0)
    800003e8:	f018                	sd	a4,32(s0)
    800003ea:	f41c                	sd	a5,40(s0)
    800003ec:	03043823          	sd	a6,48(s0)
    800003f0:	03143c23          	sd	a7,56(s0)
    int result = vprintf(fmt, ap);
    800003f4:	859a                	mv	a1,t1
    va_start(ap, fmt);
    800003f6:	fe643423          	sd	t1,-24(s0)
    int result = vprintf(fmt, ap);
    800003fa:	ebdff0ef          	jal	800002b6 <vprintf>
    va_end(ap);
    return result;
}
    800003fe:	60e2                	ld	ra,24(sp)
    80000400:	6442                	ld	s0,16(sp)
    80000402:	6125                	add	sp,sp,96
    80000404:	8082                	ret

0000000080000406 <clear_screen>:
#include "console.h"

// ANSI转义序列支持
void clear_screen(void) {
    80000406:	1141                	add	sp,sp,-16
    80000408:	e422                	sd	s0,8(sp)
    8000040a:	0800                	add	s0,sp,16
    // ESC[2J - 清除整个屏幕
    // ESC[H - 光标移动到左上角
    console_puts("\033[2J\033[H");
}
    8000040c:	6422                	ld	s0,8(sp)
    console_puts("\033[2J\033[H");
    8000040e:	00002517          	auipc	a0,0x2
    80000412:	d0a50513          	add	a0,a0,-758 # 80002118 <_etext+0x118>
}
    80000416:	0141                	add	sp,sp,16
    console_puts("\033[2J\033[H");
    80000418:	b3a1                	j	80000160 <console_puts>

000000008000041a <set_cursor_position>:

void set_cursor_position(int row, int col) {
    8000041a:	1101                	add	sp,sp,-32
    8000041c:	e822                	sd	s0,16(sp)
    8000041e:	ec06                	sd	ra,24(sp)
    80000420:	1000                	add	s0,sp,32
    char buf[16];
    int len = 0;
    
    buf[len++] = '\033';
    80000422:	6799                	lui	a5,0x6
    80000424:	b1b78793          	add	a5,a5,-1253 # 5b1b <_start-0x7fffa4e5>
    80000428:	fef41023          	sh	a5,-32(s0)
    buf[len++] = '[';
    
    // 行号
    if (row >= 10) {
    8000042c:	47a5                	li	a5,9
    8000042e:	08a7d763          	bge	a5,a0,800004bc <set_cursor_position+0xa2>
        buf[len++] = '0' + (row / 10);
    80000432:	47a9                	li	a5,10
    80000434:	02f547bb          	divw	a5,a0,a5
    80000438:	4715                	li	a4,5
    8000043a:	4691                	li	a3,4
    8000043c:	480d                	li	a6,3
    8000043e:	0307879b          	addw	a5,a5,48
    80000442:	fef40123          	sb	a5,-30(s0)
    }
    buf[len++] = '0' + (row % 10);
    80000446:	47a9                	li	a5,10
    80000448:	02f5653b          	remw	a0,a0,a5
    8000044c:	ff080613          	add	a2,a6,-16
    80000450:	9622                	add	a2,a2,s0
    buf[len++] = ';';
    80000452:	16c1                	add	a3,a3,-16 # ffffff0 <_start-0x70000010>
    80000454:	96a2                	add	a3,a3,s0
    
    // 列号
    if (col >= 10) {
    80000456:	48a5                	li	a7,9
    buf[len++] = '0' + (row % 10);
    80000458:	0305051b          	addw	a0,a0,48
    8000045c:	fea60823          	sb	a0,-16(a2)
    buf[len++] = ';';
    80000460:	03b00613          	li	a2,59
    80000464:	fec68823          	sb	a2,-16(a3)
    if (col >= 10) {
    80000468:	00b8dd63          	bge	a7,a1,80000482 <set_cursor_position+0x68>
        buf[len++] = '0' + (col / 10);
    8000046c:	02f5c7bb          	divw	a5,a1,a5
    80000470:	1741                	add	a4,a4,-16
    80000472:	008706b3          	add	a3,a4,s0
    80000476:	00380713          	add	a4,a6,3
    8000047a:	0307879b          	addw	a5,a5,48
    8000047e:	fef68823          	sb	a5,-16(a3)
    }
    buf[len++] = '0' + (col % 10);
    80000482:	47a9                	li	a5,10
    80000484:	02f5e7bb          	remw	a5,a1,a5
    80000488:	ff070693          	add	a3,a4,-16
    8000048c:	00868633          	add	a2,a3,s0
    buf[len++] = 'H';
    80000490:	0017069b          	addw	a3,a4,1
    80000494:	16c1                	add	a3,a3,-16
    80000496:	96a2                	add	a3,a3,s0
    
    console_write(buf, len);
    80000498:	fe040513          	add	a0,s0,-32
    8000049c:	0027059b          	addw	a1,a4,2
    buf[len++] = '0' + (col % 10);
    800004a0:	0307879b          	addw	a5,a5,48
    800004a4:	fef60823          	sb	a5,-16(a2)
    buf[len++] = 'H';
    800004a8:	04800793          	li	a5,72
    800004ac:	fef68823          	sb	a5,-16(a3)
    console_write(buf, len);
    800004b0:	cbdff0ef          	jal	8000016c <console_write>
}
    800004b4:	60e2                	ld	ra,24(sp)
    800004b6:	6442                	ld	s0,16(sp)
    800004b8:	6105                	add	sp,sp,32
    800004ba:	8082                	ret
    800004bc:	4711                	li	a4,4
    800004be:	468d                	li	a3,3
    buf[len++] = '[';
    800004c0:	4809                	li	a6,2
    800004c2:	b751                	j	80000446 <set_cursor_position+0x2c>

00000000800004c4 <set_foreground_color>:

void set_foreground_color(int color) {
    800004c4:	1101                	add	sp,sp,-32
    800004c6:	e822                	sd	s0,16(sp)
    800004c8:	ec06                	sd	ra,24(sp)
    800004ca:	1000                	add	s0,sp,32
    char buf[8];
    int len = 0;
    
    buf[len++] = '\033';
    800004cc:	6719                	lui	a4,0x6
    buf[len++] = '[';
    buf[len++] = '3';
    buf[len++] = '0' + color;
    800004ce:	0305079b          	addw	a5,a0,48
    buf[len++] = '\033';
    800004d2:	b1b70713          	add	a4,a4,-1253 # 5b1b <_start-0x7fffa4e5>
    800004d6:	fee41423          	sh	a4,-24(s0)
    buf[len++] = '0' + color;
    800004da:	fef405a3          	sb	a5,-21(s0)
    buf[len++] = 'm';
    
    console_write(buf, len);
    800004de:	fe840513          	add	a0,s0,-24
    buf[len++] = '3';
    800004e2:	03300713          	li	a4,51
    buf[len++] = 'm';
    800004e6:	06d00793          	li	a5,109
    console_write(buf, len);
    800004ea:	4595                	li	a1,5
    buf[len++] = '3';
    800004ec:	fee40523          	sb	a4,-22(s0)
    buf[len++] = 'm';
    800004f0:	fef40623          	sb	a5,-20(s0)
    console_write(buf, len);
    800004f4:	c79ff0ef          	jal	8000016c <console_write>
}
    800004f8:	60e2                	ld	ra,24(sp)
    800004fa:	6442                	ld	s0,16(sp)
    800004fc:	6105                	add	sp,sp,32
    800004fe:	8082                	ret

0000000080000500 <set_background_color>:

void set_background_color(int color) {
    80000500:	1101                	add	sp,sp,-32
    80000502:	e822                	sd	s0,16(sp)
    80000504:	ec06                	sd	ra,24(sp)
    80000506:	1000                	add	s0,sp,32
    char buf[8];
    int len = 0;
    
    buf[len++] = '\033';
    80000508:	6719                	lui	a4,0x6
    buf[len++] = '[';
    buf[len++] = '4';
    buf[len++] = '0' + color;
    8000050a:	0305079b          	addw	a5,a0,48
    buf[len++] = '\033';
    8000050e:	b1b70713          	add	a4,a4,-1253 # 5b1b <_start-0x7fffa4e5>
    80000512:	fee41423          	sh	a4,-24(s0)
    buf[len++] = '0' + color;
    80000516:	fef405a3          	sb	a5,-21(s0)
    buf[len++] = 'm';
    
    console_write(buf, len);
    8000051a:	fe840513          	add	a0,s0,-24
    buf[len++] = '4';
    8000051e:	03400713          	li	a4,52
    buf[len++] = 'm';
    80000522:	06d00793          	li	a5,109
    console_write(buf, len);
    80000526:	4595                	li	a1,5
    buf[len++] = '4';
    80000528:	fee40523          	sb	a4,-22(s0)
    buf[len++] = 'm';
    8000052c:	fef40623          	sb	a5,-20(s0)
    console_write(buf, len);
    80000530:	c3dff0ef          	jal	8000016c <console_write>
}
    80000534:	60e2                	ld	ra,24(sp)
    80000536:	6442                	ld	s0,16(sp)
    80000538:	6105                	add	sp,sp,32
    8000053a:	8082                	ret

000000008000053c <reset_color>:

void reset_color(void) {
    8000053c:	1141                	add	sp,sp,-16
    8000053e:	e422                	sd	s0,8(sp)
    80000540:	0800                	add	s0,sp,16
    console_puts("\033[0m");
}
    80000542:	6422                	ld	s0,8(sp)
    console_puts("\033[0m");
    80000544:	00002517          	auipc	a0,0x2
    80000548:	bdc50513          	add	a0,a0,-1060 # 80002120 <_etext+0x120>
}
    8000054c:	0141                	add	sp,sp,16
    console_puts("\033[0m");
    8000054e:	b909                	j	80000160 <console_puts>

0000000080000550 <clear_line>:

void clear_line(void) {
    80000550:	1141                	add	sp,sp,-16
    80000552:	e022                	sd	s0,0(sp)
    80000554:	e406                	sd	ra,8(sp)
    80000556:	0800                	add	s0,sp,16
    console_puts("\033[2K");  // 清除整行
    80000558:	00002517          	auipc	a0,0x2
    8000055c:	bd050513          	add	a0,a0,-1072 # 80002128 <_etext+0x128>
    80000560:	c01ff0ef          	jal	80000160 <console_puts>
    console_puts("\033[0G");  // 光标移动到行首
}
    80000564:	6402                	ld	s0,0(sp)
    80000566:	60a2                	ld	ra,8(sp)
    console_puts("\033[0G");  // 光标移动到行首
    80000568:	00002517          	auipc	a0,0x2
    8000056c:	bc850513          	add	a0,a0,-1080 # 80002130 <_etext+0x130>
}
    80000570:	0141                	add	sp,sp,16
    console_puts("\033[0G");  // 光标移动到行首
    80000572:	b6fd                	j	80000160 <console_puts>

0000000080000574 <memset>:
#include "types.h"
#include "defs.h"

// 设置内存区域为指定值
void* memset(void* dst, int c, uint64 n) {
    80000574:	1141                	add	sp,sp,-16
    80000576:	e422                	sd	s0,8(sp)
    80000578:	0800                	add	s0,sp,16
    8000057a:	00a60733          	add	a4,a2,a0
    char* cdst = (char*)dst;
    for (uint64 i = 0; i < n; i++) {
    8000057e:	ca09                	beqz	a2,80000590 <memset+0x1c>
    80000580:	0ff5f593          	zext.b	a1,a1
    80000584:	87aa                	mv	a5,a0
        cdst[i] = c;
    80000586:	00b78023          	sb	a1,0(a5)
    for (uint64 i = 0; i < n; i++) {
    8000058a:	0785                	add	a5,a5,1
    8000058c:	fee79de3          	bne	a5,a4,80000586 <memset+0x12>
    }
    return dst;
}
    80000590:	6422                	ld	s0,8(sp)
    80000592:	0141                	add	sp,sp,16
    80000594:	8082                	ret

0000000080000596 <memmove>:

// 内存移动（处理重叠区域）
void* memmove(void* dst, const void* src, uint64 n) {
    80000596:	1141                	add	sp,sp,-16
    80000598:	e422                	sd	s0,8(sp)
    8000059a:	0800                	add	s0,sp,16
    const char* s = src;
    char* d = dst;
    
    if (s < d && s + n > d) {
    8000059c:	02a5f463          	bgeu	a1,a0,800005c4 <memmove+0x2e>
    800005a0:	00c587b3          	add	a5,a1,a2
    800005a4:	02f57063          	bgeu	a0,a5,800005c4 <memmove+0x2e>
        // 从后向前拷贝，避免重叠问题
        s += n;
        d += n;
    800005a8:	00c50733          	add	a4,a0,a2
        while (n-- > 0) {
    800005ac:	ca09                	beqz	a2,800005be <memmove+0x28>
            *--d = *--s;
    800005ae:	fff7c683          	lbu	a3,-1(a5)
    800005b2:	17fd                	add	a5,a5,-1
    800005b4:	177d                	add	a4,a4,-1
    800005b6:	00d70023          	sb	a3,0(a4)
        while (n-- > 0) {
    800005ba:	fef59ae3          	bne	a1,a5,800005ae <memmove+0x18>
        while (n-- > 0) {
            *d++ = *s++;
        }
    }
    return dst;
}
    800005be:	6422                	ld	s0,8(sp)
    800005c0:	0141                	add	sp,sp,16
    800005c2:	8082                	ret
        while (n-- > 0) {
    800005c4:	00c586b3          	add	a3,a1,a2
    800005c8:	87aa                	mv	a5,a0
    800005ca:	da75                	beqz	a2,800005be <memmove+0x28>
            *d++ = *s++;
    800005cc:	0005c703          	lbu	a4,0(a1)
    800005d0:	0585                	add	a1,a1,1
    800005d2:	0785                	add	a5,a5,1
    800005d4:	fee78fa3          	sb	a4,-1(a5)
        while (n-- > 0) {
    800005d8:	fed59ae3          	bne	a1,a3,800005cc <memmove+0x36>
}
    800005dc:	6422                	ld	s0,8(sp)
    800005de:	0141                	add	sp,sp,16
    800005e0:	8082                	ret

00000000800005e2 <memcpy>:

// 内存拷贝（不处理重叠区域）
void* memcpy(void* dst, const void* src, uint64 n) {
    800005e2:	1141                	add	sp,sp,-16
    800005e4:	e422                	sd	s0,8(sp)
    800005e6:	0800                	add	s0,sp,16
    return memmove(dst, src, n); // 简单实现，使用memmove
    800005e8:	6422                	ld	s0,8(sp)
    800005ea:	0141                	add	sp,sp,16
    return memmove(dst, src, n); // 简单实现，使用memmove
    800005ec:	b76d                	j	80000596 <memmove>

00000000800005ee <print_int>:
    
    return i;
}

// 输出数字到控制台
void print_int(int32 num) {
    800005ee:	7179                	add	sp,sp,-48
    800005f0:	f022                	sd	s0,32(sp)
    800005f2:	f406                	sd	ra,40(sp)
    800005f4:	1800                	add	s0,sp,48
    if (num == -2147483648) {
    800005f6:	800007b7          	lui	a5,0x80000
    800005fa:	0af50063          	beq	a0,a5,8000069a <print_int+0xac>
    800005fe:	872a                	mv	a4,a0
    if (num < 0) {
    80000600:	02054063          	bltz	a0,80000620 <print_int+0x32>
    if (num == 0) {
    80000604:	e561                	bnez	a0,800006cc <print_int+0xde>
        buf[i++] = '0';
    80000606:	03000793          	li	a5,48
    8000060a:	fcf40823          	sb	a5,-48(s0)
    8000060e:	4585                	li	a1,1
    80000610:	fd040513          	add	a0,s0,-48
    char buf[32];
    int len = itoa_dec(num, buf);
    console_write(buf, len);
    80000614:	b59ff0ef          	jal	8000016c <console_write>
}
    80000618:	70a2                	ld	ra,40(sp)
    8000061a:	7402                	ld	s0,32(sp)
    8000061c:	6145                	add	sp,sp,48
    8000061e:	8082                	ret
        num = -num;
    80000620:	40a0073b          	negw	a4,a0
        is_negative = 1;
    80000624:	4e05                	li	t3,1
    80000626:	fd040513          	add	a0,s0,-48
    8000062a:	87aa                	mv	a5,a0
    int is_negative = 0;
    8000062c:	882a                	mv	a6,a0
    int i = 0;
    8000062e:	4581                	li	a1,0
            buf[i++] = '0' + (num % 10);
    80000630:	48a9                	li	a7,10
    80000632:	031766bb          	remw	a3,a4,a7
        while (num > 0) {
    80000636:	0805                	add	a6,a6,1
            buf[i++] = '0' + (num % 10);
    80000638:	0015831b          	addw	t1,a1,1
    8000063c:	862e                	mv	a2,a1
    8000063e:	0003059b          	sext.w	a1,t1
            num /= 10;
    80000642:	0317473b          	divw	a4,a4,a7
            buf[i++] = '0' + (num % 10);
    80000646:	0306869b          	addw	a3,a3,48
    8000064a:	fed80fa3          	sb	a3,-1(a6)
        while (num > 0) {
    8000064e:	f375                	bnez	a4,80000632 <print_int+0x44>
    if (is_negative) {
    80000650:	080e0063          	beqz	t3,800006d0 <print_int+0xe2>
        buf[i++] = '-';
    80000654:	ff058713          	add	a4,a1,-16
    80000658:	2609                	addw	a2,a2,2
    8000065a:	9722                	add	a4,a4,s0
    8000065c:	02d00693          	li	a3,45
    80000660:	0006059b          	sext.w	a1,a2
    80000664:	fed70023          	sb	a3,-32(a4)
    for (int j = 0; j < i / 2; j++) {
    80000668:	4016561b          	sraw	a2,a2,0x1
    8000066c:	fff58713          	add	a4,a1,-1
    80000670:	972a                	add	a4,a4,a0
    80000672:	00c50833          	add	a6,a0,a2
        buf[j] = buf[i - j - 1];
    80000676:	00074603          	lbu	a2,0(a4)
        char temp = buf[j];
    8000067a:	0007c683          	lbu	a3,0(a5) # ffffffff80000000 <kernel_pagetable+0xfffffffeffffc000>
    for (int j = 0; j < i / 2; j++) {
    8000067e:	0785                	add	a5,a5,1
    80000680:	177d                	add	a4,a4,-1
        buf[j] = buf[i - j - 1];
    80000682:	fec78fa3          	sb	a2,-1(a5)
        buf[i - j - 1] = temp;
    80000686:	00d700a3          	sb	a3,1(a4)
    for (int j = 0; j < i / 2; j++) {
    8000068a:	ff0796e3          	bne	a5,a6,80000676 <print_int+0x88>
    console_write(buf, len);
    8000068e:	adfff0ef          	jal	8000016c <console_write>
}
    80000692:	70a2                	ld	ra,40(sp)
    80000694:	7402                	ld	s0,32(sp)
    80000696:	6145                	add	sp,sp,48
    80000698:	8082                	ret
    8000069a:	fd040513          	add	a0,s0,-48
    8000069e:	00002697          	auipc	a3,0x2
    800006a2:	a9b68693          	add	a3,a3,-1381 # 80002139 <_etext+0x139>
    if (num == -2147483648) {
    800006a6:	87aa                	mv	a5,a0
        while (min_str[j] != '\0') {
    800006a8:	02d00713          	li	a4,45
            buf[i++] = min_str[j++];
    800006ac:	00e78023          	sb	a4,0(a5)
        while (min_str[j] != '\0') {
    800006b0:	0006c703          	lbu	a4,0(a3)
    800006b4:	85be                	mv	a1,a5
    800006b6:	0685                	add	a3,a3,1
    800006b8:	0785                	add	a5,a5,1
    800006ba:	fb6d                	bnez	a4,800006ac <print_int+0xbe>
            buf[i++] = min_str[j++];
    800006bc:	9d89                	subw	a1,a1,a0
    800006be:	2585                	addw	a1,a1,1
    console_write(buf, len);
    800006c0:	aadff0ef          	jal	8000016c <console_write>
}
    800006c4:	70a2                	ld	ra,40(sp)
    800006c6:	7402                	ld	s0,32(sp)
    800006c8:	6145                	add	sp,sp,48
    800006ca:	8082                	ret
    int is_negative = 0;
    800006cc:	4e01                	li	t3,0
    800006ce:	bfa1                	j	80000626 <print_int+0x38>
    for (int j = 0; j < i / 2; j++) {
    800006d0:	4013561b          	sraw	a2,t1,0x1
    800006d4:	fe41                	bnez	a2,8000066c <print_int+0x7e>
            buf[i++] = '0' + (num % 10);
    800006d6:	4585                	li	a1,1
    800006d8:	bf35                	j	80000614 <print_int+0x26>

00000000800006da <print_uint>:

void print_uint(uint32 num, uint32 base, int uppercase) {
    800006da:	7179                	add	sp,sp,-48
    800006dc:	f022                	sd	s0,32(sp)
    800006de:	f406                	sd	ra,40(sp)
    800006e0:	1800                	add	s0,sp,48
    800006e2:	86aa                	mv	a3,a0
    const char *digits = uppercase ? hex_digits_upper : hex_digits_lower;
    800006e4:	00002317          	auipc	t1,0x2
    800006e8:	a6430313          	add	t1,t1,-1436 # 80002148 <_etext+0x148>
    800006ec:	e609                	bnez	a2,800006f6 <print_uint+0x1c>
    800006ee:	00002317          	auipc	t1,0x2
    800006f2:	a7230313          	add	t1,t1,-1422 # 80002160 <_etext+0x160>
    if (num == 0) {
    800006f6:	ee91                	bnez	a3,80000712 <print_uint+0x38>
        buf[i++] = '0';
    800006f8:	03000793          	li	a5,48
    800006fc:	fcf40823          	sb	a5,-48(s0)
    80000700:	4585                	li	a1,1
    80000702:	fd040513          	add	a0,s0,-48
    char buf[32];
    int len = utoa_base(num, base, uppercase, buf);
    console_write(buf, len);
    80000706:	a67ff0ef          	jal	8000016c <console_write>
}
    8000070a:	70a2                	ld	ra,40(sp)
    8000070c:	7402                	ld	s0,32(sp)
    8000070e:	6145                	add	sp,sp,48
    80000710:	8082                	ret
    80000712:	fd040513          	add	a0,s0,-48
    80000716:	87aa                	mv	a5,a0
    if (num == 0) {
    80000718:	862a                	mv	a2,a0
            buf[i++] = digits[num % base];
    8000071a:	02b6f73b          	remuw	a4,a3,a1
    8000071e:	8832                	mv	a6,a2
        while (num > 0) {
    80000720:	0605                	add	a2,a2,1
    80000722:	0006889b          	sext.w	a7,a3
            buf[i++] = digits[num % base];
    80000726:	1702                	sll	a4,a4,0x20
    80000728:	9301                	srl	a4,a4,0x20
    8000072a:	971a                	add	a4,a4,t1
    8000072c:	00074703          	lbu	a4,0(a4)
            num /= base;
    80000730:	02b6d6bb          	divuw	a3,a3,a1
            buf[i++] = digits[num % base];
    80000734:	fee60fa3          	sb	a4,-1(a2)
        while (num > 0) {
    80000738:	feb8f1e3          	bgeu	a7,a1,8000071a <print_uint+0x40>
            buf[i++] = digits[num % base];
    8000073c:	40a805bb          	subw	a1,a6,a0
    80000740:	2585                	addw	a1,a1,1
    for (int j = 0; j < i / 2; j++) {
    80000742:	4015d81b          	sraw	a6,a1,0x1
    80000746:	fc0800e3          	beqz	a6,80000706 <print_uint+0x2c>
    8000074a:	fff58713          	add	a4,a1,-1
    8000074e:	972a                	add	a4,a4,a0
    80000750:	982a                	add	a6,a6,a0
        buf[j] = buf[i - j - 1];
    80000752:	00074603          	lbu	a2,0(a4)
        char temp = buf[j];
    80000756:	0007c683          	lbu	a3,0(a5)
    for (int j = 0; j < i / 2; j++) {
    8000075a:	0785                	add	a5,a5,1
    8000075c:	177d                	add	a4,a4,-1
        buf[j] = buf[i - j - 1];
    8000075e:	fec78fa3          	sb	a2,-1(a5)
        buf[i - j - 1] = temp;
    80000762:	00d700a3          	sb	a3,1(a4)
    for (int j = 0; j < i / 2; j++) {
    80000766:	ff0796e3          	bne	a5,a6,80000752 <print_uint+0x78>
    console_write(buf, len);
    8000076a:	a03ff0ef          	jal	8000016c <console_write>
}
    8000076e:	70a2                	ld	ra,40(sp)
    80000770:	7402                	ld	s0,32(sp)
    80000772:	6145                	add	sp,sp,48
    80000774:	8082                	ret

0000000080000776 <print_pointer>:

void print_pointer(uintptr_t ptr) {
    80000776:	1101                	add	sp,sp,-32
    80000778:	e822                	sd	s0,16(sp)
    8000077a:	e426                	sd	s1,8(sp)
    8000077c:	ec06                	sd	ra,24(sp)
    8000077e:	1000                	add	s0,sp,32
    80000780:	84aa                	mv	s1,a0
    console_puts("0x");
    80000782:	00002517          	auipc	a0,0x2
    80000786:	9f650513          	add	a0,a0,-1546 # 80002178 <_etext+0x178>
    8000078a:	9d7ff0ef          	jal	80000160 <console_puts>
    print_uint(ptr, 16, 0);
}
    8000078e:	6442                	ld	s0,16(sp)
    80000790:	60e2                	ld	ra,24(sp)
    print_uint(ptr, 16, 0);
    80000792:	8526                	mv	a0,s1
}
    80000794:	64a2                	ld	s1,8(sp)
    print_uint(ptr, 16, 0);
    80000796:	4601                	li	a2,0
    80000798:	45c1                	li	a1,16
}
    8000079a:	6105                	add	sp,sp,32
    print_uint(ptr, 16, 0);
    8000079c:	bf3d                	j	800006da <print_uint>

000000008000079e <create_pagetable>:
#include "memlayout.h"

static void map_region(pagetable_t pt, uint64 va, uint64 pa, uint64 size, int perm);
// 创建空页表
pagetable_t create_pagetable(void)
{
    8000079e:	1101                	add	sp,sp,-32
    800007a0:	e822                	sd	s0,16(sp)
    800007a2:	e426                	sd	s1,8(sp)
    800007a4:	ec06                	sd	ra,24(sp)
    800007a6:	1000                	add	s0,sp,32
    pagetable_t pt = (pagetable_t)alloc_page();
    800007a8:	7a6000ef          	jal	80000f4e <alloc_page>
    800007ac:	84aa                	mv	s1,a0
    if(pt) {
    800007ae:	c509                	beqz	a0,800007b8 <create_pagetable+0x1a>
        memset(pt, 0, PAGE_SIZE);
    800007b0:	6605                	lui	a2,0x1
    800007b2:	4581                	li	a1,0
    800007b4:	dc1ff0ef          	jal	80000574 <memset>
    }
    return pt;
}
    800007b8:	60e2                	ld	ra,24(sp)
    800007ba:	6442                	ld	s0,16(sp)
    800007bc:	8526                	mv	a0,s1
    800007be:	64a2                	ld	s1,8(sp)
    800007c0:	6105                	add	sp,sp,32
    800007c2:	8082                	ret

00000000800007c4 <free_pagetable>:

// 释放页表（递归释放）
void free_pagetable(pagetable_t pt, int level)
{
    800007c4:	7139                	add	sp,sp,-64
    800007c6:	f822                	sd	s0,48(sp)
    800007c8:	fc06                	sd	ra,56(sp)
    800007ca:	f426                	sd	s1,40(sp)
    800007cc:	f04a                	sd	s2,32(sp)
    800007ce:	ec4e                	sd	s3,24(sp)
    800007d0:	e852                	sd	s4,16(sp)
    800007d2:	e456                	sd	s5,8(sp)
    800007d4:	0080                	add	s0,sp,64
    if((uint64)pt % PAGE_SIZE != 0 || pt == 0)
    800007d6:	03451793          	sll	a5,a0,0x34
    800007da:	eba1                	bnez	a5,8000082a <free_pagetable+0x66>
    800007dc:	8a2a                	mv	s4,a0
    800007de:	c531                	beqz	a0,8000082a <free_pagetable+0x66>
        panic("free_pagetable: invalid page table");
    
    // 递归释放下级页表
    if(level > 0) {
    800007e0:	02b05a63          	blez	a1,80000814 <free_pagetable+0x50>
    800007e4:	6905                	lui	s2,0x1
    800007e6:	84aa                	mv	s1,a0
    800007e8:	992a                	add	s2,s2,a0
        for(int i = 0; i < 512; i++) {
            pte_t pte = pt[i];
            if(pte & PTE_V && (pte & (PTE_R|PTE_W|PTE_X)) == 0) {
    800007ea:	4985                	li	s3,1
                uint64 child = PTE2PA(pte);
                free_pagetable((pagetable_t)child, level - 1);
    800007ec:	fff58a9b          	addw	s5,a1,-1
    800007f0:	a021                	j	800007f8 <free_pagetable+0x34>
        for(int i = 0; i < 512; i++) {
    800007f2:	04a1                	add	s1,s1,8
    800007f4:	03248063          	beq	s1,s2,80000814 <free_pagetable+0x50>
            pte_t pte = pt[i];
    800007f8:	609c                	ld	a5,0(s1)
            if(pte & PTE_V && (pte & (PTE_R|PTE_W|PTE_X)) == 0) {
    800007fa:	00f7f713          	and	a4,a5,15
    800007fe:	ff371ae3          	bne	a4,s3,800007f2 <free_pagetable+0x2e>
                uint64 child = PTE2PA(pte);
    80000802:	83a9                	srl	a5,a5,0xa
                free_pagetable((pagetable_t)child, level - 1);
    80000804:	85d6                	mv	a1,s5
    80000806:	00c79513          	sll	a0,a5,0xc
        for(int i = 0; i < 512; i++) {
    8000080a:	04a1                	add	s1,s1,8
                free_pagetable((pagetable_t)child, level - 1);
    8000080c:	fb9ff0ef          	jal	800007c4 <free_pagetable>
        for(int i = 0; i < 512; i++) {
    80000810:	ff2494e3          	bne	s1,s2,800007f8 <free_pagetable+0x34>
            }
        }
    }
    
    free_page(pt);
}
    80000814:	7442                	ld	s0,48(sp)
    80000816:	70e2                	ld	ra,56(sp)
    80000818:	74a2                	ld	s1,40(sp)
    8000081a:	7902                	ld	s2,32(sp)
    8000081c:	69e2                	ld	s3,24(sp)
    8000081e:	6aa2                	ld	s5,8(sp)
    free_page(pt);
    80000820:	8552                	mv	a0,s4
}
    80000822:	6a42                	ld	s4,16(sp)
    80000824:	6121                	add	sp,sp,64
    free_page(pt);
    80000826:	7a80006f          	j	80000fce <free_page>
        panic("free_pagetable: invalid page table");
    8000082a:	00002517          	auipc	a0,0x2
    8000082e:	95650513          	add	a0,a0,-1706 # 80002180 <_etext+0x180>
    80000832:	a53ff0ef          	jal	80000284 <panic>

0000000080000836 <walk_lookup>:
}

// 页表遍历（必要时创建）
pte_t* walk_create(pagetable_t pt, uint64 va, int alloc)
{
    if(va >= MAXVA) panic("walk_create: virtual address too high");
    80000836:	57fd                	li	a5,-1
    80000838:	83e9                	srl	a5,a5,0x1a
    8000083a:	872a                	mv	a4,a0
    8000083c:	46f9                	li	a3,30
    8000083e:	02b7e763          	bltu	a5,a1,8000086c <walk_lookup+0x36>
    
    pagetable_t cur = pt;
    pte_t *pte;
    
    for(int level = 2; level >= 0; level--) {
        pte = &cur[PX(level, va)];
    80000842:	00d5d7b3          	srl	a5,a1,a3
    80000846:	1ff7f793          	and	a5,a5,511
    8000084a:	078e                	sll	a5,a5,0x3
    8000084c:	00f70533          	add	a0,a4,a5
        if(*pte & PTE_V) {
    80000850:	611c                	ld	a5,0(a0)
    80000852:	0017f713          	and	a4,a5,1
    80000856:	cb09                	beqz	a4,80000868 <walk_lookup+0x32>
            // 有效PTE，进入下一级
            cur = (pagetable_t)PTE2PA(*pte);
    80000858:	83a9                	srl	a5,a5,0xa
    for(int level = 2; level >= 0; level--) {
    8000085a:	36dd                	addw	a3,a3,-9
    8000085c:	460d                	li	a2,3
            cur = (pagetable_t)PTE2PA(*pte);
    8000085e:	00c79713          	sll	a4,a5,0xc
    for(int level = 2; level >= 0; level--) {
    80000862:	fec690e3          	bne	a3,a2,80000842 <walk_lookup+0xc>
    80000866:	8082                	ret
        } else {
            // PTE无效
            if(!alloc) return 0;
    80000868:	4501                	li	a0,0
}
    8000086a:	8082                	ret
{
    8000086c:	1141                	add	sp,sp,-16
    8000086e:	e022                	sd	s0,0(sp)
    80000870:	e406                	sd	ra,8(sp)
    80000872:	0800                	add	s0,sp,16
    if(va >= MAXVA) panic("walk_create: virtual address too high");
    80000874:	00002517          	auipc	a0,0x2
    80000878:	93450513          	add	a0,a0,-1740 # 800021a8 <_etext+0x1a8>
    8000087c:	a09ff0ef          	jal	80000284 <panic>

0000000080000880 <walk_create>:
{
    80000880:	7139                	add	sp,sp,-64
    80000882:	f822                	sd	s0,48(sp)
    80000884:	fc06                	sd	ra,56(sp)
    80000886:	f426                	sd	s1,40(sp)
    80000888:	f04a                	sd	s2,32(sp)
    8000088a:	ec4e                	sd	s3,24(sp)
    8000088c:	e852                	sd	s4,16(sp)
    8000088e:	e456                	sd	s5,8(sp)
    80000890:	e05a                	sd	s6,0(sp)
    80000892:	0080                	add	s0,sp,64
    if(va >= MAXVA) panic("walk_create: virtual address too high");
    80000894:	57fd                	li	a5,-1
    80000896:	83e9                	srl	a5,a5,0x1a
    80000898:	06b7e663          	bltu	a5,a1,80000904 <walk_create+0x84>
    8000089c:	89ae                	mv	s3,a1
    8000089e:	892a                	mv	s2,a0
    800008a0:	8a32                	mv	s4,a2
    800008a2:	4b79                	li	s6,30
    800008a4:	4a8d                	li	s5,3
        pte = &cur[PX(level, va)];
    800008a6:	0169d4b3          	srl	s1,s3,s6
    800008aa:	1ff4f493          	and	s1,s1,511
    800008ae:	048e                	sll	s1,s1,0x3
    800008b0:	94ca                	add	s1,s1,s2
        if(*pte & PTE_V) {
    800008b2:	0004b903          	ld	s2,0(s1)
    800008b6:	00197793          	and	a5,s2,1
    800008ba:	c395                	beqz	a5,800008de <walk_create+0x5e>
            cur = (pagetable_t)PTE2PA(*pte);
    800008bc:	00a95913          	srl	s2,s2,0xa
    800008c0:	0932                	sll	s2,s2,0xc
    for(int level = 2; level >= 0; level--) {
    800008c2:	3b5d                	addw	s6,s6,-9
    800008c4:	ff5b11e3          	bne	s6,s5,800008a6 <walk_create+0x26>
            *pte = PA2PTE((uint64)new_pt) | PTE_V;
            cur = new_pt;
        }
    }
    return pte;
}
    800008c8:	70e2                	ld	ra,56(sp)
    800008ca:	7442                	ld	s0,48(sp)
    800008cc:	7902                	ld	s2,32(sp)
    800008ce:	69e2                	ld	s3,24(sp)
    800008d0:	6a42                	ld	s4,16(sp)
    800008d2:	6aa2                	ld	s5,8(sp)
    800008d4:	6b02                	ld	s6,0(sp)
    800008d6:	8526                	mv	a0,s1
    800008d8:	74a2                	ld	s1,40(sp)
    800008da:	6121                	add	sp,sp,64
    800008dc:	8082                	ret
            if(!alloc) return 0;
    800008de:	020a0163          	beqz	s4,80000900 <walk_create+0x80>
            pagetable_t new_pt = (pagetable_t)alloc_page();
    800008e2:	66c000ef          	jal	80000f4e <alloc_page>
    800008e6:	892a                	mv	s2,a0
            if(new_pt == 0) return 0;
    800008e8:	cd01                	beqz	a0,80000900 <walk_create+0x80>
            memset(new_pt, 0, PAGE_SIZE);
    800008ea:	6605                	lui	a2,0x1
    800008ec:	4581                	li	a1,0
    800008ee:	c87ff0ef          	jal	80000574 <memset>
            *pte = PA2PTE((uint64)new_pt) | PTE_V;
    800008f2:	00c95793          	srl	a5,s2,0xc
    800008f6:	07aa                	sll	a5,a5,0xa
    800008f8:	0017e793          	or	a5,a5,1
    800008fc:	e09c                	sd	a5,0(s1)
            cur = new_pt;
    800008fe:	b7d1                	j	800008c2 <walk_create+0x42>
            if(!alloc) return 0;
    80000900:	4481                	li	s1,0
    80000902:	b7d9                	j	800008c8 <walk_create+0x48>
    if(va >= MAXVA) panic("walk_create: virtual address too high");
    80000904:	00002517          	auipc	a0,0x2
    80000908:	8a450513          	add	a0,a0,-1884 # 800021a8 <_etext+0x1a8>
    8000090c:	979ff0ef          	jal	80000284 <panic>

0000000080000910 <map_region>:
    cprintf("kvminit: kernel page table created\n");
}

// 映射连续内存区域
void map_region(pagetable_t pt, uint64 va, uint64 pa, uint64 size, int perm)
{
    80000910:	715d                	add	sp,sp,-80
    80000912:	f84a                	sd	s2,48(sp)
    if(size % PAGE_SIZE != 0)
    80000914:	6905                	lui	s2,0x1
{
    80000916:	e0a2                	sd	s0,64(sp)
    80000918:	e486                	sd	ra,72(sp)
    8000091a:	fc26                	sd	s1,56(sp)
    8000091c:	f44e                	sd	s3,40(sp)
    8000091e:	f052                	sd	s4,32(sp)
    80000920:	ec56                	sd	s5,24(sp)
    80000922:	e85a                	sd	s6,16(sp)
    80000924:	e45e                	sd	s7,8(sp)
    80000926:	e062                	sd	s8,0(sp)
    80000928:	0880                	add	s0,sp,80
    if(size % PAGE_SIZE != 0)
    8000092a:	197d                	add	s2,s2,-1 # fff <_start-0x7ffff001>
    8000092c:	0126f7b3          	and	a5,a3,s2
    80000930:	ebd1                	bnez	a5,800009c4 <map_region+0xb4>
    80000932:	84b6                	mv	s1,a3
        panic("map_region: size not page aligned");
    
    for(uint64 i = 0; i < size; i += PAGE_SIZE) {
    80000934:	cab1                	beqz	a3,80000988 <map_region+0x78>
    if(va % PAGE_SIZE != 0 || pa % PAGE_SIZE != 0)
    80000936:	00c5e7b3          	or	a5,a1,a2
    8000093a:	0127f7b3          	and	a5,a5,s2
    8000093e:	8b2e                	mv	s6,a1
    80000940:	8bb2                	mv	s7,a2
    80000942:	e7ad                	bnez	a5,800009ac <map_region+0x9c>
    for(uint64 i = 0; i < size; i += PAGE_SIZE) {
    80000944:	6c05                	lui	s8,0x1
    80000946:	89aa                	mv	s3,a0
    80000948:	8a3a                	mv	s4,a4
    8000094a:	40bc0ab3          	sub	s5,s8,a1
    8000094e:	a801                	j	8000095e <map_region+0x4e>
        if(map_page(pt, va + i, pa + i, perm) < 0) {
    80000950:	9b62                	add	s6,s6,s8
    80000952:	9be2                	add	s7,s7,s8
    if(va % PAGE_SIZE != 0 || pa % PAGE_SIZE != 0)
    80000954:	017b67b3          	or	a5,s6,s7
    80000958:	0127f7b3          	and	a5,a5,s2
    8000095c:	eba1                	bnez	a5,800009ac <map_region+0x9c>
    pte_t *pte = walk_create(pt, va, 1);
    8000095e:	4605                	li	a2,1
    80000960:	85da                	mv	a1,s6
    80000962:	854e                	mv	a0,s3
    80000964:	f1dff0ef          	jal	80000880 <walk_create>
    if(pte == 0) return -1;
    80000968:	cd05                	beqz	a0,800009a0 <map_region+0x90>
    if(*pte & PTE_V) {
    8000096a:	611c                	ld	a5,0(a0)
    8000096c:	8b85                	and	a5,a5,1
    8000096e:	e7a9                	bnez	a5,800009b8 <map_region+0xa8>
    *pte = PA2PTE(pa) | perm | PTE_V;
    80000970:	00cbd793          	srl	a5,s7,0xc
    80000974:	07aa                	sll	a5,a5,0xa
    80000976:	0147e7b3          	or	a5,a5,s4
    8000097a:	0017e793          	or	a5,a5,1
    8000097e:	e11c                	sd	a5,0(a0)
    for(uint64 i = 0; i < size; i += PAGE_SIZE) {
    80000980:	016a87b3          	add	a5,s5,s6
    80000984:	fc97e6e3          	bltu	a5,s1,80000950 <map_region+0x40>
            panic("map_region: failed to map page");
        }
    }
}
    80000988:	60a6                	ld	ra,72(sp)
    8000098a:	6406                	ld	s0,64(sp)
    8000098c:	74e2                	ld	s1,56(sp)
    8000098e:	7942                	ld	s2,48(sp)
    80000990:	79a2                	ld	s3,40(sp)
    80000992:	7a02                	ld	s4,32(sp)
    80000994:	6ae2                	ld	s5,24(sp)
    80000996:	6b42                	ld	s6,16(sp)
    80000998:	6ba2                	ld	s7,8(sp)
    8000099a:	6c02                	ld	s8,0(sp)
    8000099c:	6161                	add	sp,sp,80
    8000099e:	8082                	ret
            panic("map_region: failed to map page");
    800009a0:	00002517          	auipc	a0,0x2
    800009a4:	87850513          	add	a0,a0,-1928 # 80002218 <_etext+0x218>
    800009a8:	8ddff0ef          	jal	80000284 <panic>
        panic("map_page: unaligned address");
    800009ac:	00002517          	auipc	a0,0x2
    800009b0:	84c50513          	add	a0,a0,-1972 # 800021f8 <_etext+0x1f8>
    800009b4:	8d1ff0ef          	jal	80000284 <panic>
        panic("map_page: remapping existing page");
    800009b8:	00002517          	auipc	a0,0x2
    800009bc:	88050513          	add	a0,a0,-1920 # 80002238 <_etext+0x238>
    800009c0:	8c5ff0ef          	jal	80000284 <panic>
        panic("map_region: size not page aligned");
    800009c4:	00002517          	auipc	a0,0x2
    800009c8:	80c50513          	add	a0,a0,-2036 # 800021d0 <_etext+0x1d0>
    800009cc:	8b9ff0ef          	jal	80000284 <panic>

00000000800009d0 <map_page>:
{
    800009d0:	1101                	add	sp,sp,-32
    800009d2:	e822                	sd	s0,16(sp)
    800009d4:	ec06                	sd	ra,24(sp)
    800009d6:	e426                	sd	s1,8(sp)
    800009d8:	e04a                	sd	s2,0(sp)
    800009da:	1000                	add	s0,sp,32
    if(va % PAGE_SIZE != 0 || pa % PAGE_SIZE != 0)
    800009dc:	00c5e7b3          	or	a5,a1,a2
    800009e0:	17d2                	sll	a5,a5,0x34
    800009e2:	eb95                	bnez	a5,80000a16 <map_page+0x46>
    800009e4:	84b2                	mv	s1,a2
    pte_t *pte = walk_create(pt, va, 1);
    800009e6:	4605                	li	a2,1
    800009e8:	8936                	mv	s2,a3
    800009ea:	e97ff0ef          	jal	80000880 <walk_create>
    if(pte == 0) return -1;
    800009ee:	c115                	beqz	a0,80000a12 <map_page+0x42>
    if(*pte & PTE_V) {
    800009f0:	611c                	ld	a5,0(a0)
    800009f2:	8b85                	and	a5,a5,1
    800009f4:	e79d                	bnez	a5,80000a22 <map_page+0x52>
    *pte = PA2PTE(pa) | perm | PTE_V;
    800009f6:	80b1                	srl	s1,s1,0xc
    800009f8:	04aa                	sll	s1,s1,0xa
    800009fa:	0124e4b3          	or	s1,s1,s2
    800009fe:	0014e493          	or	s1,s1,1
    80000a02:	e104                	sd	s1,0(a0)
    return 0;
    80000a04:	4501                	li	a0,0
}
    80000a06:	60e2                	ld	ra,24(sp)
    80000a08:	6442                	ld	s0,16(sp)
    80000a0a:	64a2                	ld	s1,8(sp)
    80000a0c:	6902                	ld	s2,0(sp)
    80000a0e:	6105                	add	sp,sp,32
    80000a10:	8082                	ret
    if(pte == 0) return -1;
    80000a12:	557d                	li	a0,-1
    80000a14:	bfcd                	j	80000a06 <map_page+0x36>
        panic("map_page: unaligned address");
    80000a16:	00001517          	auipc	a0,0x1
    80000a1a:	7e250513          	add	a0,a0,2018 # 800021f8 <_etext+0x1f8>
    80000a1e:	867ff0ef          	jal	80000284 <panic>
        panic("map_page: remapping existing page");
    80000a22:	00002517          	auipc	a0,0x2
    80000a26:	81650513          	add	a0,a0,-2026 # 80002238 <_etext+0x238>
    80000a2a:	85bff0ef          	jal	80000284 <panic>

0000000080000a2e <unmap_page>:
    if(va >= MAXVA) panic("walk_create: virtual address too high");
    80000a2e:	57fd                	li	a5,-1
    80000a30:	83e9                	srl	a5,a5,0x1a
    80000a32:	4779                	li	a4,30
    80000a34:	02b7ea63          	bltu	a5,a1,80000a68 <unmap_page+0x3a>
        pte = &cur[PX(level, va)];
    80000a38:	00e5d7b3          	srl	a5,a1,a4
    80000a3c:	1ff7f793          	and	a5,a5,511
    80000a40:	078e                	sll	a5,a5,0x3
    80000a42:	97aa                	add	a5,a5,a0
        if(*pte & PTE_V) {
    80000a44:	6388                	ld	a0,0(a5)
    80000a46:	00157693          	and	a3,a0,1
    80000a4a:	ce89                	beqz	a3,80000a64 <unmap_page+0x36>
            cur = (pagetable_t)PTE2PA(*pte);
    80000a4c:	8129                	srl	a0,a0,0xa
    for(int level = 2; level >= 0; level--) {
    80000a4e:	375d                	addw	a4,a4,-9
    80000a50:	468d                	li	a3,3
            cur = (pagetable_t)PTE2PA(*pte);
    80000a52:	0532                	sll	a0,a0,0xc
    for(int level = 2; level >= 0; level--) {
    80000a54:	fed712e3          	bne	a4,a3,80000a38 <unmap_page+0xa>
    *pte = 0; // 清除PTE
    80000a58:	0007b023          	sd	zero,0(a5)
    asm volatile("sfence.vma zero, %0" : : "r" (va));
    80000a5c:	12b00073          	sfence.vma	zero,a1
    return 0;
    80000a60:	4501                	li	a0,0
    80000a62:	8082                	ret
        return -1; // 未映射
    80000a64:	557d                	li	a0,-1
}
    80000a66:	8082                	ret
{
    80000a68:	1141                	add	sp,sp,-16
    80000a6a:	e022                	sd	s0,0(sp)
    80000a6c:	e406                	sd	ra,8(sp)
    80000a6e:	0800                	add	s0,sp,16
    if(va >= MAXVA) panic("walk_create: virtual address too high");
    80000a70:	00001517          	auipc	a0,0x1
    80000a74:	73850513          	add	a0,a0,1848 # 800021a8 <_etext+0x1a8>
    80000a78:	80dff0ef          	jal	80000284 <panic>

0000000080000a7c <dump_pagetable>:
{
    80000a7c:	711d                	add	sp,sp,-96
    80000a7e:	e8a2                	sd	s0,80(sp)
    80000a80:	fc4e                	sd	s3,56(sp)
    80000a82:	f852                	sd	s4,48(sp)
    80000a84:	f456                	sd	s5,40(sp)
    80000a86:	f05a                	sd	s6,32(sp)
    80000a88:	ec5e                	sd	s7,24(sp)
    80000a8a:	e862                	sd	s8,16(sp)
    80000a8c:	e466                	sd	s9,8(sp)
    80000a8e:	ec86                	sd	ra,88(sp)
    80000a90:	e4a6                	sd	s1,72(sp)
    80000a92:	e0ca                	sd	s2,64(sp)
    80000a94:	1080                	add	s0,sp,96
            cprintf("%s[%d]: PTE %p -> PA %p perm: ", 
    80000a96:	00359793          	sll	a5,a1,0x3
            for(int l = 0; l < 2 - level; l++) cprintf("  ");
    80000a9a:	4a89                	li	s5,2
            cprintf("%s[%d]: PTE %p -> PA %p perm: ", 
    80000a9c:	00002c17          	auipc	s8,0x2
    80000aa0:	87cc0c13          	add	s8,s8,-1924 # 80002318 <level_names.0>
{
    80000aa4:	8bae                	mv	s7,a1
    80000aa6:	8a2a                	mv	s4,a0
    for(int i = 0; i < 512; i++) {
    80000aa8:	4981                	li	s3,0
            for(int l = 0; l < 2 - level; l++) cprintf("  ");
    80000aaa:	40ba8abb          	subw	s5,s5,a1
            cprintf("%s[%d]: PTE %p -> PA %p perm: ", 
    80000aae:	9c3e                	add	s8,s8,a5
    80000ab0:	00001c97          	auipc	s9,0x1
    80000ab4:	7b8c8c93          	add	s9,s9,1976 # 80002268 <_etext+0x268>
            for(int l = 0; l < 2 - level; l++) cprintf("  ");
    80000ab8:	00001b17          	auipc	s6,0x1
    80000abc:	7a8b0b13          	add	s6,s6,1960 # 80002260 <_etext+0x260>
    80000ac0:	a039                	j	80000ace <dump_pagetable+0x52>
    for(int i = 0; i < 512; i++) {
    80000ac2:	2985                	addw	s3,s3,1
    80000ac4:	20000793          	li	a5,512
    80000ac8:	0a21                	add	s4,s4,8
    80000aca:	08f98163          	beq	s3,a5,80000b4c <dump_pagetable+0xd0>
        pte_t pte = pt[i];
    80000ace:	000a3903          	ld	s2,0(s4)
        if(pte & PTE_V) {
    80000ad2:	00197793          	and	a5,s2,1
    80000ad6:	d7f5                	beqz	a5,80000ac2 <dump_pagetable+0x46>
            for(int l = 0; l < 2 - level; l++) cprintf("  ");
    80000ad8:	01505963          	blez	s5,80000aea <dump_pagetable+0x6e>
    80000adc:	4481                	li	s1,0
    80000ade:	2485                	addw	s1,s1,1
    80000ae0:	855a                	mv	a0,s6
    80000ae2:	f68ff0ef          	jal	8000024a <cprintf>
    80000ae6:	ff549ce3          	bne	s1,s5,80000ade <dump_pagetable+0x62>
            cprintf("%s[%d]: PTE %p -> PA %p perm: ", 
    80000aea:	000c3583          	ld	a1,0(s8)
                   level_names[level], i, pte, PTE2PA(pte));
    80000aee:	00a95493          	srl	s1,s2,0xa
            cprintf("%s[%d]: PTE %p -> PA %p perm: ", 
    80000af2:	04b2                	sll	s1,s1,0xc
    80000af4:	8726                	mv	a4,s1
    80000af6:	86ca                	mv	a3,s2
    80000af8:	864e                	mv	a2,s3
    80000afa:	8566                	mv	a0,s9
    80000afc:	f4eff0ef          	jal	8000024a <cprintf>
            if(pte & PTE_R) cprintf("R");
    80000b00:	00297793          	and	a5,s2,2
    80000b04:	efc9                	bnez	a5,80000b9e <dump_pagetable+0x122>
            if(pte & PTE_W) cprintf("W"); 
    80000b06:	00497793          	and	a5,s2,4
    80000b0a:	e3d9                	bnez	a5,80000b90 <dump_pagetable+0x114>
            if(pte & PTE_X) cprintf("X");
    80000b0c:	00897793          	and	a5,s2,8
    80000b10:	ebad                	bnez	a5,80000b82 <dump_pagetable+0x106>
            if(pte & PTE_U) cprintf("U");
    80000b12:	01097793          	and	a5,s2,16
    80000b16:	efb9                	bnez	a5,80000b74 <dump_pagetable+0xf8>
            if(pte & PTE_G) cprintf("G");
    80000b18:	02097793          	and	a5,s2,32
    80000b1c:	e7a9                	bnez	a5,80000b66 <dump_pagetable+0xea>
            cprintf("\n");
    80000b1e:	00001517          	auipc	a0,0x1
    80000b22:	56250513          	add	a0,a0,1378 # 80002080 <_etext+0x80>
    80000b26:	f24ff0ef          	jal	8000024a <cprintf>
            if(level > 0 && (pte & (PTE_R|PTE_W|PTE_X)) == 0) {
    80000b2a:	f9705ce3          	blez	s7,80000ac2 <dump_pagetable+0x46>
    80000b2e:	00e97913          	and	s2,s2,14
    80000b32:	f80918e3          	bnez	s2,80000ac2 <dump_pagetable+0x46>
                dump_pagetable((pagetable_t)PTE2PA(pte), level - 1);
    80000b36:	fffb859b          	addw	a1,s7,-1
    80000b3a:	8526                	mv	a0,s1
    80000b3c:	f41ff0ef          	jal	80000a7c <dump_pagetable>
    for(int i = 0; i < 512; i++) {
    80000b40:	2985                	addw	s3,s3,1
    80000b42:	20000793          	li	a5,512
    80000b46:	0a21                	add	s4,s4,8
    80000b48:	f8f993e3          	bne	s3,a5,80000ace <dump_pagetable+0x52>
}
    80000b4c:	60e6                	ld	ra,88(sp)
    80000b4e:	6446                	ld	s0,80(sp)
    80000b50:	64a6                	ld	s1,72(sp)
    80000b52:	6906                	ld	s2,64(sp)
    80000b54:	79e2                	ld	s3,56(sp)
    80000b56:	7a42                	ld	s4,48(sp)
    80000b58:	7aa2                	ld	s5,40(sp)
    80000b5a:	7b02                	ld	s6,32(sp)
    80000b5c:	6be2                	ld	s7,24(sp)
    80000b5e:	6c42                	ld	s8,16(sp)
    80000b60:	6ca2                	ld	s9,8(sp)
    80000b62:	6125                	add	sp,sp,96
    80000b64:	8082                	ret
            if(pte & PTE_G) cprintf("G");
    80000b66:	00001517          	auipc	a0,0x1
    80000b6a:	74250513          	add	a0,a0,1858 # 800022a8 <_etext+0x2a8>
    80000b6e:	edcff0ef          	jal	8000024a <cprintf>
    80000b72:	b775                	j	80000b1e <dump_pagetable+0xa2>
            if(pte & PTE_U) cprintf("U");
    80000b74:	00001517          	auipc	a0,0x1
    80000b78:	72c50513          	add	a0,a0,1836 # 800022a0 <_etext+0x2a0>
    80000b7c:	eceff0ef          	jal	8000024a <cprintf>
    80000b80:	bf61                	j	80000b18 <dump_pagetable+0x9c>
            if(pte & PTE_X) cprintf("X");
    80000b82:	00001517          	auipc	a0,0x1
    80000b86:	71650513          	add	a0,a0,1814 # 80002298 <_etext+0x298>
    80000b8a:	ec0ff0ef          	jal	8000024a <cprintf>
    80000b8e:	b751                	j	80000b12 <dump_pagetable+0x96>
            if(pte & PTE_W) cprintf("W"); 
    80000b90:	00001517          	auipc	a0,0x1
    80000b94:	70050513          	add	a0,a0,1792 # 80002290 <_etext+0x290>
    80000b98:	eb2ff0ef          	jal	8000024a <cprintf>
    80000b9c:	bf85                	j	80000b0c <dump_pagetable+0x90>
            if(pte & PTE_R) cprintf("R");
    80000b9e:	00001517          	auipc	a0,0x1
    80000ba2:	6ea50513          	add	a0,a0,1770 # 80002288 <_etext+0x288>
    80000ba6:	ea4ff0ef          	jal	8000024a <cprintf>
    80000baa:	bfb1                	j	80000b06 <dump_pagetable+0x8a>

0000000080000bac <kvminit>:
{
    80000bac:	1101                	add	sp,sp,-32
    80000bae:	e822                	sd	s0,16(sp)
    80000bb0:	e426                	sd	s1,8(sp)
    80000bb2:	ec06                	sd	ra,24(sp)
    80000bb4:	e04a                	sd	s2,0(sp)
    80000bb6:	1000                	add	s0,sp,32
    pagetable_t pt = (pagetable_t)alloc_page();
    80000bb8:	396000ef          	jal	80000f4e <alloc_page>
    80000bbc:	84aa                	mv	s1,a0
    if(pt) {
    80000bbe:	c509                	beqz	a0,80000bc8 <kvminit+0x1c>
        memset(pt, 0, PAGE_SIZE);
    80000bc0:	6605                	lui	a2,0x1
    80000bc2:	4581                	li	a1,0
    80000bc4:	9b1ff0ef          	jal	80000574 <memset>
    map_region(kernel_pagetable, KERNBASE, KERNBASE, 
    80000bc8:	4605                	li	a2,1
    80000bca:	067e                	sll	a2,a2,0x1f
    kernel_pagetable = create_pagetable();
    80000bcc:	00003917          	auipc	s2,0x3
    80000bd0:	43490913          	add	s2,s2,1076 # 80004000 <kernel_pagetable>
    map_region(kernel_pagetable, KERNBASE, KERNBASE, 
    80000bd4:	85b2                	mv	a1,a2
    80000bd6:	8526                	mv	a0,s1
    80000bd8:	4729                	li	a4,10
    80000bda:	80001697          	auipc	a3,0x80001
    80000bde:	42668693          	add	a3,a3,1062 # 2000 <_start-0x7fffe000>
    kernel_pagetable = create_pagetable();
    80000be2:	00993023          	sd	s1,0(s2)
    map_region(kernel_pagetable, KERNBASE, KERNBASE, 
    80000be6:	d2bff0ef          	jal	80000910 <map_region>
    map_region(kernel_pagetable, (uint64)etext, (uint64)etext,
    80000bea:	00093503          	ld	a0,0(s2)
    80000bee:	46c5                	li	a3,17
               (uint64)etext - KERNBASE, PTE_R | PTE_X);
    80000bf0:	00001617          	auipc	a2,0x1
    80000bf4:	41060613          	add	a2,a2,1040 # 80002000 <_etext>
    map_region(kernel_pagetable, (uint64)etext, (uint64)etext,
    80000bf8:	06ee                	sll	a3,a3,0x1b
    80000bfa:	8e91                	sub	a3,a3,a2
    80000bfc:	85b2                	mv	a1,a2
    80000bfe:	4719                	li	a4,6
    80000c00:	d11ff0ef          	jal	80000910 <map_region>
    map_region(kernel_pagetable, UART0, UART0, PAGE_SIZE, PTE_R | PTE_W);
    80000c04:	00093503          	ld	a0,0(s2)
    80000c08:	4719                	li	a4,6
    80000c0a:	6685                	lui	a3,0x1
    80000c0c:	10000637          	lui	a2,0x10000
    80000c10:	100005b7          	lui	a1,0x10000
    80000c14:	cfdff0ef          	jal	80000910 <map_region>
    map_region(kernel_pagetable, VIRTIO0, VIRTIO0, PAGE_SIZE, PTE_R | PTE_W);
    80000c18:	00093503          	ld	a0,0(s2)
    80000c1c:	4719                	li	a4,6
    80000c1e:	6685                	lui	a3,0x1
    80000c20:	10001637          	lui	a2,0x10001
    80000c24:	100015b7          	lui	a1,0x10001
    80000c28:	ce9ff0ef          	jal	80000910 <map_region>
}
    80000c2c:	6442                	ld	s0,16(sp)
    80000c2e:	60e2                	ld	ra,24(sp)
    80000c30:	64a2                	ld	s1,8(sp)
    80000c32:	6902                	ld	s2,0(sp)
    cprintf("kvminit: kernel page table created\n");
    80000c34:	00001517          	auipc	a0,0x1
    80000c38:	67c50513          	add	a0,a0,1660 # 800022b0 <_etext+0x2b0>
}
    80000c3c:	6105                	add	sp,sp,32
    cprintf("kvminit: kernel page table created\n");
    80000c3e:	e0cff06f          	j	8000024a <cprintf>

0000000080000c42 <kvminithart>:
// SATP寄存器构造宏
//#define MAKE_SATP(pagetable) (8L << 60 | ((uint64)pagetable) >> 12)

// 激活内核页表
void kvminithart(void)
{
    80000c42:	1141                	add	sp,sp,-16
    80000c44:	e422                	sd	s0,8(sp)
    80000c46:	0800                	add	s0,sp,16
    w_satp(MAKE_SATP(kernel_pagetable));
    80000c48:	00003797          	auipc	a5,0x3
    80000c4c:	3b87b783          	ld	a5,952(a5) # 80004000 <kernel_pagetable>
    80000c50:	577d                	li	a4,-1
    80000c52:	177e                	sll	a4,a4,0x3f
    80000c54:	83b1                	srl	a5,a5,0xc
    80000c56:	8fd9                	or	a5,a5,a4
}

static inline void
w_satp(uint64 x)
{
    asm volatile("csrw satp, %0" :: "r"(x));
    80000c58:	18079073          	csrw	satp,a5

// TLB屏障指令，用于刷新TLB[citation:10]
static inline void
sfence_vma()
{
    asm volatile("sfence.vma zero, zero");
    80000c5c:	12000073          	sfence.vma
    sfence_vma(); // 刷新TLB
    
    cprintf("kvminithart: virtual memory enabled\n");
}
    80000c60:	6422                	ld	s0,8(sp)
    cprintf("kvminithart: virtual memory enabled\n");
    80000c62:	00001517          	auipc	a0,0x1
    80000c66:	67650513          	add	a0,a0,1654 # 800022d8 <_etext+0x2d8>
}
    80000c6a:	0141                	add	sp,sp,16
    cprintf("kvminithart: virtual memory enabled\n");
    80000c6c:	ddeff06f          	j	8000024a <cprintf>

0000000080000c70 <test_physical_memory>:
#include "memlayout.h"
#include "mmu.h"
#include "test_mem.h"

void test_physical_memory(void)
{
    80000c70:	1101                	add	sp,sp,-32
    80000c72:	ec06                	sd	ra,24(sp)
    80000c74:	e822                	sd	s0,16(sp)
    80000c76:	e426                	sd	s1,8(sp)
    80000c78:	1000                	add	s0,sp,32
    80000c7a:	e04a                	sd	s2,0(sp)
    cprintf("=== Testing Physical Memory Manager ===\n");
    80000c7c:	00001517          	auipc	a0,0x1
    80000c80:	6b450513          	add	a0,a0,1716 # 80002330 <level_names.0+0x18>
    80000c84:	dc6ff0ef          	jal	8000024a <cprintf>
    
    pmm_stats();
    80000c88:	536000ef          	jal	800011be <pmm_stats>
    
    // 测试基本分配
    void *page1 = alloc_page();
    80000c8c:	2c2000ef          	jal	80000f4e <alloc_page>
    80000c90:	84aa                	mv	s1,a0
    void *page2 = alloc_page();
    80000c92:	2bc000ef          	jal	80000f4e <alloc_page>
    80000c96:	892a                	mv	s2,a0
    
    if(page1 == 0 || page2 == 0) {
    80000c98:	ccb1                	beqz	s1,80000cf4 <test_physical_memory+0x84>
    80000c9a:	c139                	beqz	a0,80000ce0 <test_physical_memory+0x70>
        panic("test_physical_memory: alloc_page failed");
    }
    
    if(page1 == page2) {
    80000c9c:	06a48f63          	beq	s1,a0,80000d1a <test_physical_memory+0xaa>
        panic("test_physical_memory: duplicate page allocation");
    }
    
    // 测试页对齐
    if((uint64)page1 % PAGE_SIZE != 0 || (uint64)page2 % PAGE_SIZE != 0) {
    80000ca0:	03449793          	sll	a5,s1,0x34
    80000ca4:	c3a5                	beqz	a5,80000d04 <test_physical_memory+0x94>
        panic("test_physical_memory: page not aligned");
    80000ca6:	00001517          	auipc	a0,0x1
    80000caa:	71250513          	add	a0,a0,1810 # 800023b8 <level_names.0+0xa0>
    80000cae:	dd6ff0ef          	jal	80000284 <panic>
    }
    
    // 测试数据读写
    *(uint64*)page1 = 0x123456789ABCDEF0;
    80000cb2:	00002797          	auipc	a5,0x2
    80000cb6:	9a67b783          	ld	a5,-1626(a5) # 80002658 <level_names.0+0x340>
    80000cba:	e09c                	sd	a5,0(s1)
    if(*(uint64*)page1 != 0x123456789ABCDEF0) {
        panic("test_physical_memory: data write failed");
    }
    
    // 测试释放和重新分配
    free_page(page1);
    80000cbc:	8526                	mv	a0,s1
    80000cbe:	310000ef          	jal	80000fce <free_page>
    void *page3 = alloc_page();
    80000cc2:	28c000ef          	jal	80000f4e <alloc_page>
    
    pmm_stats();
    80000cc6:	4f8000ef          	jal	800011be <pmm_stats>
    cprintf("Physical memory test passed!\n");
}
    80000cca:	6442                	ld	s0,16(sp)
    80000ccc:	60e2                	ld	ra,24(sp)
    80000cce:	64a2                	ld	s1,8(sp)
    80000cd0:	6902                	ld	s2,0(sp)
    cprintf("Physical memory test passed!\n");
    80000cd2:	00001517          	auipc	a0,0x1
    80000cd6:	70e50513          	add	a0,a0,1806 # 800023e0 <level_names.0+0xc8>
}
    80000cda:	6105                	add	sp,sp,32
    cprintf("Physical memory test passed!\n");
    80000cdc:	d6eff06f          	j	8000024a <cprintf>
        panic("test_physical_memory: alloc_page failed");
    80000ce0:	00001517          	auipc	a0,0x1
    80000ce4:	68050513          	add	a0,a0,1664 # 80002360 <level_names.0+0x48>
    80000ce8:	d9cff0ef          	jal	80000284 <panic>
    if((uint64)page1 % PAGE_SIZE != 0 || (uint64)page2 % PAGE_SIZE != 0) {
    80000cec:	03449793          	sll	a5,s1,0x34
    80000cf0:	fbdd                	bnez	a5,80000ca6 <test_physical_memory+0x36>
    80000cf2:	b7c1                	j	80000cb2 <test_physical_memory+0x42>
        panic("test_physical_memory: alloc_page failed");
    80000cf4:	00001517          	auipc	a0,0x1
    80000cf8:	66c50513          	add	a0,a0,1644 # 80002360 <level_names.0+0x48>
    80000cfc:	d88ff0ef          	jal	80000284 <panic>
    if(page1 == page2) {
    80000d00:	00090663          	beqz	s2,80000d0c <test_physical_memory+0x9c>
    if((uint64)page1 % PAGE_SIZE != 0 || (uint64)page2 % PAGE_SIZE != 0) {
    80000d04:	1952                	sll	s2,s2,0x34
    80000d06:	fa0910e3          	bnez	s2,80000ca6 <test_physical_memory+0x36>
    80000d0a:	b765                	j	80000cb2 <test_physical_memory+0x42>
        panic("test_physical_memory: duplicate page allocation");
    80000d0c:	00001517          	auipc	a0,0x1
    80000d10:	67c50513          	add	a0,a0,1660 # 80002388 <level_names.0+0x70>
    80000d14:	d70ff0ef          	jal	80000284 <panic>
    if((uint64)page1 % PAGE_SIZE != 0 || (uint64)page2 % PAGE_SIZE != 0) {
    80000d18:	b7f5                	j	80000d04 <test_physical_memory+0x94>
        panic("test_physical_memory: duplicate page allocation");
    80000d1a:	00001517          	auipc	a0,0x1
    80000d1e:	66e50513          	add	a0,a0,1646 # 80002388 <level_names.0+0x70>
    80000d22:	d62ff0ef          	jal	80000284 <panic>
    80000d26:	bfad                	j	80000ca0 <test_physical_memory+0x30>

0000000080000d28 <test_pagetable>:

void test_pagetable(void)
{
    80000d28:	7179                	add	sp,sp,-48
    80000d2a:	f406                	sd	ra,40(sp)
    80000d2c:	f022                	sd	s0,32(sp)
    80000d2e:	ec26                	sd	s1,24(sp)
    80000d30:	1800                	add	s0,sp,48
    80000d32:	e84a                	sd	s2,16(sp)
    80000d34:	e44e                	sd	s3,8(sp)
    cprintf("=== Testing Page Table Manager ===\n");
    80000d36:	00001517          	auipc	a0,0x1
    80000d3a:	6ca50513          	add	a0,a0,1738 # 80002400 <level_names.0+0xe8>
    80000d3e:	d0cff0ef          	jal	8000024a <cprintf>
    
    pagetable_t pt = create_pagetable();
    80000d42:	a5dff0ef          	jal	8000079e <create_pagetable>
    80000d46:	84aa                	mv	s1,a0
    if(pt == 0) {
    80000d48:	c955                	beqz	a0,80000dfc <test_pagetable+0xd4>
        panic("test_pagetable: create_pagetable failed");
    }
    
    // 测试映射
    uint64 va = 0x1000000; // 测试虚拟地址
    uint64 pa = (uint64)alloc_page();
    80000d4a:	204000ef          	jal	80000f4e <alloc_page>
    80000d4e:	89aa                	mv	s3,a0
    
    if(map_page(pt, va, pa, PTE_R | PTE_W) < 0) {
    80000d50:	862a                	mv	a2,a0
    80000d52:	4699                	li	a3,6
    80000d54:	010005b7          	lui	a1,0x1000
    80000d58:	8526                	mv	a0,s1
    80000d5a:	c77ff0ef          	jal	800009d0 <map_page>
    80000d5e:	0a054663          	bltz	a0,80000e0a <test_pagetable+0xe2>
        panic("test_pagetable: map_page failed");
    }
    
    // 测试地址转换
    pte_t *pte = walk_lookup(pt, va);
    80000d62:	010005b7          	lui	a1,0x1000
    80000d66:	8526                	mv	a0,s1
    80000d68:	acfff0ef          	jal	80000836 <walk_lookup>
    80000d6c:	892a                	mv	s2,a0
    if(pte == 0 || !(*pte & PTE_V)) {
    80000d6e:	cd35                	beqz	a0,80000dea <test_pagetable+0xc2>
    80000d70:	611c                	ld	a5,0(a0)
    80000d72:	0017f713          	and	a4,a5,1
    80000d76:	cb35                	beqz	a4,80000dea <test_pagetable+0xc2>
        panic("test_pagetable: walk_lookup failed");
    }
    
    if(PTE2PA(*pte) != pa) {
    80000d78:	00a7d713          	srl	a4,a5,0xa
    80000d7c:	0732                	sll	a4,a4,0xc
    80000d7e:	01370a63          	beq	a4,s3,80000d92 <test_pagetable+0x6a>
        panic("test_pagetable: address translation failed");
    80000d82:	00001517          	auipc	a0,0x1
    80000d86:	71650513          	add	a0,a0,1814 # 80002498 <level_names.0+0x180>
    80000d8a:	cfaff0ef          	jal	80000284 <panic>
    }
    
    // 测试权限位
    if(!(*pte & PTE_R) || !(*pte & PTE_W)) {
    80000d8e:	00093783          	ld	a5,0(s2)
    80000d92:	8b99                	and	a5,a5,6
    80000d94:	4719                	li	a4,6
    80000d96:	00e78863          	beq	a5,a4,80000da6 <test_pagetable+0x7e>
        panic("test_pagetable: permission bits incorrect");
    80000d9a:	00001517          	auipc	a0,0x1
    80000d9e:	72e50513          	add	a0,a0,1838 # 800024c8 <level_names.0+0x1b0>
    80000da2:	ce2ff0ef          	jal	80000284 <panic>
    }
    
    // 测试数据访问
    *(uint64*)va = 0xDEADBEEF;
    80000da6:	37ab77b7          	lui	a5,0x37ab7
    80000daa:	078a                	sll	a5,a5,0x2
    80000dac:	01000737          	lui	a4,0x1000
    80000db0:	eef78793          	add	a5,a5,-273 # 37ab6eef <_start-0x48549111>
    80000db4:	e31c                	sd	a5,0(a4)
    if(*(uint64*)va != 0xDEADBEEF) {
        panic("test_pagetable: data access through page table failed");
    }
    
    cprintf("Page table contents:\n");
    80000db6:	00001517          	auipc	a0,0x1
    80000dba:	74250513          	add	a0,a0,1858 # 800024f8 <level_names.0+0x1e0>
    80000dbe:	c8cff0ef          	jal	8000024a <cprintf>
    dump_pagetable(pt, 2);
    80000dc2:	4589                	li	a1,2
    80000dc4:	8526                	mv	a0,s1
    80000dc6:	cb7ff0ef          	jal	80000a7c <dump_pagetable>
    
    free_pagetable(pt, 2);
    80000dca:	8526                	mv	a0,s1
    80000dcc:	4589                	li	a1,2
    80000dce:	9f7ff0ef          	jal	800007c4 <free_pagetable>
    cprintf("Page table test passed!\n");
}
    80000dd2:	7402                	ld	s0,32(sp)
    80000dd4:	70a2                	ld	ra,40(sp)
    80000dd6:	64e2                	ld	s1,24(sp)
    80000dd8:	6942                	ld	s2,16(sp)
    80000dda:	69a2                	ld	s3,8(sp)
    cprintf("Page table test passed!\n");
    80000ddc:	00001517          	auipc	a0,0x1
    80000de0:	73450513          	add	a0,a0,1844 # 80002510 <level_names.0+0x1f8>
}
    80000de4:	6145                	add	sp,sp,48
    cprintf("Page table test passed!\n");
    80000de6:	c64ff06f          	j	8000024a <cprintf>
        panic("test_pagetable: walk_lookup failed");
    80000dea:	00001517          	auipc	a0,0x1
    80000dee:	68650513          	add	a0,a0,1670 # 80002470 <level_names.0+0x158>
    80000df2:	c92ff0ef          	jal	80000284 <panic>
    if(PTE2PA(*pte) != pa) {
    80000df6:	00093783          	ld	a5,0(s2)
    80000dfa:	bfbd                	j	80000d78 <test_pagetable+0x50>
        panic("test_pagetable: create_pagetable failed");
    80000dfc:	00001517          	auipc	a0,0x1
    80000e00:	62c50513          	add	a0,a0,1580 # 80002428 <level_names.0+0x110>
    80000e04:	c80ff0ef          	jal	80000284 <panic>
    80000e08:	b789                	j	80000d4a <test_pagetable+0x22>
        panic("test_pagetable: map_page failed");
    80000e0a:	00001517          	auipc	a0,0x1
    80000e0e:	64650513          	add	a0,a0,1606 # 80002450 <level_names.0+0x138>
    80000e12:	c72ff0ef          	jal	80000284 <panic>
    80000e16:	b7b1                	j	80000d62 <test_pagetable+0x3a>

0000000080000e18 <test_virtual_memory>:

void test_virtual_memory(void)
{
    80000e18:	1141                	add	sp,sp,-16
    80000e1a:	e022                	sd	s0,0(sp)
    80000e1c:	e406                	sd	ra,8(sp)
    80000e1e:	0800                	add	s0,sp,16
    cprintf("=== Testing Virtual Memory ===\n");
    80000e20:	00001517          	auipc	a0,0x1
    80000e24:	71050513          	add	a0,a0,1808 # 80002530 <level_names.0+0x218>
    80000e28:	c22ff0ef          	jal	8000024a <cprintf>
    asm volatile("csrr %0, satp" : "=r"(x));
    80000e2c:	180027f3          	csrr	a5,satp
    
    // 保存当前satp
    uint64 old_satp = r_satp();
    
    // 初始化并启用内核页表
    kvminit();
    80000e30:	d7dff0ef          	jal	80000bac <kvminit>
    kvminithart();
    80000e34:	e0fff0ef          	jal	80000c42 <kvminithart>
    
    // 测试内核功能仍然正常
    printf("Kernel is still alive after enabling paging!\n");
    80000e38:	00001517          	auipc	a0,0x1
    80000e3c:	71850513          	add	a0,a0,1816 # 80002550 <level_names.0+0x238>
    80000e40:	d96ff0ef          	jal	800003d6 <printf>
    
    // 测试UART访问（通过设备映射）
    volatile uint32 *uart = (uint32*)UART0;
    uint32 uart_value = uart[0]; // 读取UART寄存器
    80000e44:	100007b7          	lui	a5,0x10000
    80000e48:	438c                	lw	a1,0(a5)
    
    printf("UART access through virtual memory: 0x%x\n", uart_value);
    80000e4a:	00001517          	auipc	a0,0x1
    80000e4e:	73650513          	add	a0,a0,1846 # 80002580 <level_names.0+0x268>
    80000e52:	d84ff0ef          	jal	800003d6 <printf>
    // 恢复原页表（如果需要）
    // w_satp(old_satp);
    // sfence_vma();
    
    printf("Virtual memory test passed!\n");
    80000e56:	6402                	ld	s0,0(sp)
    80000e58:	60a2                	ld	ra,8(sp)
    printf("Virtual memory test passed!\n");
    80000e5a:	00001517          	auipc	a0,0x1
    80000e5e:	75650513          	add	a0,a0,1878 # 800025b0 <level_names.0+0x298>
    80000e62:	0141                	add	sp,sp,16
    printf("Virtual memory test passed!\n");
    80000e64:	d72ff06f          	j	800003d6 <printf>

0000000080000e68 <initlock>:
#include "spinlock.h"

// 初始化自旋锁函数
void initlock(spinlock_t *lock, char *name) {
    80000e68:	1141                	add	sp,sp,-16
    80000e6a:	e422                	sd	s0,8(sp)
    80000e6c:	0800                	add	s0,sp,16
    lock->locked = 0;
    lock->name = name;
}
    80000e6e:	6422                	ld	s0,8(sp)
    lock->locked = 0;
    80000e70:	00050023          	sb	zero,0(a0)
    lock->name = name;
    80000e74:	e50c                	sd	a1,8(a0)
}
    80000e76:	0141                	add	sp,sp,16
    80000e78:	8082                	ret

0000000080000e7a <spin_lock>:

// 获取自旋锁
void spin_lock(spinlock_t *lock) {
    80000e7a:	1141                	add	sp,sp,-16
    80000e7c:	00357713          	and	a4,a0,3
    80000e80:	e422                	sd	s0,8(sp)
    // 使用原子操作尝试获取锁，避免多核竞争 [citation:8]
    while (__sync_lock_test_and_set(&lock->locked, 1) == 1) {
    80000e82:	0037171b          	sllw	a4,a4,0x3
void spin_lock(spinlock_t *lock) {
    80000e86:	0800                	add	s0,sp,16
    while (__sync_lock_test_and_set(&lock->locked, 1) == 1) {
    80000e88:	4685                	li	a3,1
void spin_lock(spinlock_t *lock) {
    80000e8a:	9971                	and	a0,a0,-4
    while (__sync_lock_test_and_set(&lock->locked, 1) == 1) {
    80000e8c:	00e696bb          	sllw	a3,a3,a4
    80000e90:	4605                	li	a2,1
    80000e92:	a011                	j	80000e96 <spin_lock+0x1c>
        // 锁被占用时，让CPU核心短暂休息（对于RISC-V，可使用wfi指令或直接循环）
        asm volatile("nop"); // 简单的空操作，避免过度消耗
    80000e94:	0001                	nop
    while (__sync_lock_test_and_set(&lock->locked, 1) == 1) {
    80000e96:	44d527af          	amoor.w.aq	a5,a3,(a0)
    80000e9a:	00e7d7bb          	srlw	a5,a5,a4
    80000e9e:	0ff7f793          	zext.b	a5,a5
    80000ea2:	fec789e3          	beq	a5,a2,80000e94 <spin_lock+0x1a>
    }
    // 内存屏障，确保临界区内的负载和存储不会越过此边界 [citation:5]
    __sync_synchronize();
    80000ea6:	0ff0000f          	fence
}
    80000eaa:	6422                	ld	s0,8(sp)
    80000eac:	0141                	add	sp,sp,16
    80000eae:	8082                	ret

0000000080000eb0 <spin_trylock>:

// 尝试获取自旋锁
int spin_trylock(spinlock_t *lock) {
    80000eb0:	1141                	add	sp,sp,-16
    // 原子性地尝试将锁设置为1，并返回旧值 [citation:4]
    if (__sync_lock_test_and_set(&lock->locked, 1) == 0) {
    80000eb2:	00357713          	and	a4,a0,3
int spin_trylock(spinlock_t *lock) {
    80000eb6:	e422                	sd	s0,8(sp)
    if (__sync_lock_test_and_set(&lock->locked, 1) == 0) {
    80000eb8:	0037171b          	sllw	a4,a4,0x3
int spin_trylock(spinlock_t *lock) {
    80000ebc:	0800                	add	s0,sp,16
    if (__sync_lock_test_and_set(&lock->locked, 1) == 0) {
    80000ebe:	4685                	li	a3,1
    80000ec0:	9971                	and	a0,a0,-4
    80000ec2:	00e696bb          	sllw	a3,a3,a4
    80000ec6:	44d527af          	amoor.w.aq	a5,a3,(a0)
    80000eca:	00e7d7bb          	srlw	a5,a5,a4
    80000ece:	0ff7f793          	zext.b	a5,a5
        __sync_synchronize(); // 获取成功，添加内存屏障
        return 0; // 成功
    }
    return 1; // 失败
    80000ed2:	4505                	li	a0,1
    if (__sync_lock_test_and_set(&lock->locked, 1) == 0) {
    80000ed4:	c781                	beqz	a5,80000edc <spin_trylock+0x2c>
}
    80000ed6:	6422                	ld	s0,8(sp)
    80000ed8:	0141                	add	sp,sp,16
    80000eda:	8082                	ret
        __sync_synchronize(); // 获取成功，添加内存屏障
    80000edc:	0ff0000f          	fence
}
    80000ee0:	6422                	ld	s0,8(sp)
        return 0; // 成功
    80000ee2:	4501                	li	a0,0
}
    80000ee4:	0141                	add	sp,sp,16
    80000ee6:	8082                	ret

0000000080000ee8 <spin_unlock>:

// 释放自旋锁
void spin_unlock(spinlock_t *lock) {
    80000ee8:	1141                	add	sp,sp,-16
    80000eea:	e422                	sd	s0,8(sp)
    80000eec:	0800                	add	s0,sp,16
    __sync_synchronize(); // 释放前的内存屏障
    80000eee:	0ff0000f          	fence
    // 原子性地释放锁 [citation:4]
    __sync_lock_release(&lock->locked);
    80000ef2:	0ff0000f          	fence
    80000ef6:	00050023          	sb	zero,0(a0)
}
    80000efa:	6422                	ld	s0,8(sp)
    80000efc:	0141                	add	sp,sp,16
    80000efe:	8082                	ret

0000000080000f00 <acquire>:

// 为兼容性创建别名
void acquire(spinlock_t *lock) {
    80000f00:	1141                	add	sp,sp,-16
    80000f02:	00357713          	and	a4,a0,3
    80000f06:	e422                	sd	s0,8(sp)
    while (__sync_lock_test_and_set(&lock->locked, 1) == 1) {
    80000f08:	0037171b          	sllw	a4,a4,0x3
void acquire(spinlock_t *lock) {
    80000f0c:	0800                	add	s0,sp,16
    while (__sync_lock_test_and_set(&lock->locked, 1) == 1) {
    80000f0e:	4685                	li	a3,1
void acquire(spinlock_t *lock) {
    80000f10:	9971                	and	a0,a0,-4
    while (__sync_lock_test_and_set(&lock->locked, 1) == 1) {
    80000f12:	00e696bb          	sllw	a3,a3,a4
    80000f16:	4605                	li	a2,1
    80000f18:	a011                	j	80000f1c <acquire+0x1c>
        asm volatile("nop"); // 简单的空操作，避免过度消耗
    80000f1a:	0001                	nop
    while (__sync_lock_test_and_set(&lock->locked, 1) == 1) {
    80000f1c:	44d527af          	amoor.w.aq	a5,a3,(a0)
    80000f20:	00e7d7bb          	srlw	a5,a5,a4
    80000f24:	0ff7f793          	zext.b	a5,a5
    80000f28:	fec789e3          	beq	a5,a2,80000f1a <acquire+0x1a>
    __sync_synchronize();
    80000f2c:	0ff0000f          	fence
    spin_lock(lock);
}
    80000f30:	6422                	ld	s0,8(sp)
    80000f32:	0141                	add	sp,sp,16
    80000f34:	8082                	ret

0000000080000f36 <release>:

void release(spinlock_t *lock) {
    80000f36:	1141                	add	sp,sp,-16
    80000f38:	e422                	sd	s0,8(sp)
    80000f3a:	0800                	add	s0,sp,16
    80000f3c:	0ff0000f          	fence
    80000f40:	0ff0000f          	fence
    80000f44:	00050023          	sb	zero,0(a0)
    80000f48:	6422                	ld	s0,8(sp)
    80000f4a:	0141                	add	sp,sp,16
    80000f4c:	8082                	ret

0000000080000f4e <alloc_page>:
    }
}

// 分配单页
void* alloc_page(void)
{
    80000f4e:	1101                	add	sp,sp,-32
    80000f50:	e822                	sd	s0,16(sp)
    80000f52:	e426                	sd	s1,8(sp)
    80000f54:	e04a                	sd	s2,0(sp)
    80000f56:	ec06                	sd	ra,24(sp)
    80000f58:	1000                	add	s0,sp,32
    acquire(&pmm.lock);
    80000f5a:	00001497          	auipc	s1,0x1
    80000f5e:	70648493          	add	s1,s1,1798 # 80002660 <pmm>
    80000f62:	8526                	mv	a0,s1
    80000f64:	f9dff0ef          	jal	80000f00 <acquire>
    
    if(pmm.freelist == 0) {
    80000f68:	0104b903          	ld	s2,16(s1)
    80000f6c:	04090863          	beqz	s2,80000fbc <alloc_page+0x6e>
        panic("alloc_page: out of memory");
    }
    
    struct run *r = pmm.freelist;
    pmm.freelist = r->next;
    pmm.free_pages--;
    80000f70:	7094                	ld	a3,32(s1)
    pmm.freelist = r->next;
    80000f72:	00093583          	ld	a1,0(s2)
    
    // 标记页面为已分配
    uint64 page_index = ((uint64)r - KERNBASE) / PAGE_SIZE;
    pmm.page_allocated[page_index / 8] |= (1 << (page_index % 8));
    80000f76:	7498                	ld	a4,40(s1)
    uint64 page_index = ((uint64)r - KERNBASE) / PAGE_SIZE;
    80000f78:	800007b7          	lui	a5,0x80000
    80000f7c:	97ca                	add	a5,a5,s2
    pmm.page_allocated[page_index / 8] |= (1 << (page_index % 8));
    80000f7e:	00f7d613          	srl	a2,a5,0xf
    pmm.free_pages--;
    80000f82:	16fd                	add	a3,a3,-1 # fff <_start-0x7ffff001>
    pmm.freelist = r->next;
    80000f84:	e88c                	sd	a1,16(s1)
    pmm.page_allocated[page_index / 8] |= (1 << (page_index % 8));
    80000f86:	9732                	add	a4,a4,a2
    pmm.free_pages--;
    80000f88:	f094                	sd	a3,32(s1)
    pmm.page_allocated[page_index / 8] |= (1 << (page_index % 8));
    80000f8a:	00074683          	lbu	a3,0(a4) # 1000000 <_start-0x7f000000>
    uint64 page_index = ((uint64)r - KERNBASE) / PAGE_SIZE;
    80000f8e:	83b1                	srl	a5,a5,0xc
    pmm.page_allocated[page_index / 8] |= (1 << (page_index % 8));
    80000f90:	4605                	li	a2,1
    80000f92:	8b9d                	and	a5,a5,7
    80000f94:	00f617bb          	sllw	a5,a2,a5
    80000f98:	8fd5                	or	a5,a5,a3
    
    // 清空页面内容
    memset(r, 0, PAGE_SIZE);
    80000f9a:	6605                	lui	a2,0x1
    80000f9c:	4581                	li	a1,0
    pmm.page_allocated[page_index / 8] |= (1 << (page_index % 8));
    80000f9e:	00f70023          	sb	a5,0(a4)
    memset(r, 0, PAGE_SIZE);
    80000fa2:	854a                	mv	a0,s2
    80000fa4:	dd0ff0ef          	jal	80000574 <memset>
    
    release(&pmm.lock);
    80000fa8:	8526                	mv	a0,s1
    80000faa:	f8dff0ef          	jal	80000f36 <release>
    return (void*)r;
}
    80000fae:	60e2                	ld	ra,24(sp)
    80000fb0:	6442                	ld	s0,16(sp)
    80000fb2:	64a2                	ld	s1,8(sp)
    80000fb4:	854a                	mv	a0,s2
    80000fb6:	6902                	ld	s2,0(sp)
    80000fb8:	6105                	add	sp,sp,32
    80000fba:	8082                	ret
        release(&pmm.lock);
    80000fbc:	8526                	mv	a0,s1
    80000fbe:	f79ff0ef          	jal	80000f36 <release>
        panic("alloc_page: out of memory");
    80000fc2:	00001517          	auipc	a0,0x1
    80000fc6:	60e50513          	add	a0,a0,1550 # 800025d0 <level_names.0+0x2b8>
    80000fca:	abaff0ef          	jal	80000284 <panic>

0000000080000fce <free_page>:

// 释放页面
void free_page(void *page)
{
    80000fce:	7179                	add	sp,sp,-48
    80000fd0:	f022                	sd	s0,32(sp)
    80000fd2:	f406                	sd	ra,40(sp)
    80000fd4:	ec26                	sd	s1,24(sp)
    80000fd6:	e84a                	sd	s2,16(sp)
    80000fd8:	e44e                	sd	s3,8(sp)
    80000fda:	1800                	add	s0,sp,48
    if((uint64)page % PAGE_SIZE != 0 || (uint64)page < KERNBASE || 
    80000fdc:	03451793          	sll	a5,a0,0x34
    80000fe0:	e7a5                	bnez	a5,80001048 <free_page+0x7a>
    80000fe2:	800004b7          	lui	s1,0x80000
    80000fe6:	94aa                	add	s1,s1,a0
    80000fe8:	080007b7          	lui	a5,0x8000
    80000fec:	89aa                	mv	s3,a0
    80000fee:	04f4fd63          	bgeu	s1,a5,80001048 <free_page+0x7a>
       (uint64)page >= PHYSTOP) {
        panic("free_page: invalid page");
    }
    
    acquire(&pmm.lock);
    80000ff2:	00001917          	auipc	s2,0x1
    80000ff6:	66e90913          	add	s2,s2,1646 # 80002660 <pmm>
    80000ffa:	854a                	mv	a0,s2
    80000ffc:	f05ff0ef          	jal	80000f00 <acquire>
    
    // 标记页面为未分配
    uint64 page_index = ((uint64)page - KERNBASE) / PAGE_SIZE;
    pmm.page_allocated[page_index / 8] &= ~(1 << (page_index % 8));
    80001000:	02893703          	ld	a4,40(s2)
    80001004:	00f4d793          	srl	a5,s1,0xf
    uint64 page_index = ((uint64)page - KERNBASE) / PAGE_SIZE;
    80001008:	80b1                	srl	s1,s1,0xc
    pmm.page_allocated[page_index / 8] &= ~(1 << (page_index % 8));
    8000100a:	973e                	add	a4,a4,a5
    8000100c:	00074683          	lbu	a3,0(a4)
    80001010:	889d                	and	s1,s1,7
    80001012:	4785                	li	a5,1
    80001014:	009797bb          	sllw	a5,a5,s1
    80001018:	fff7c793          	not	a5,a5
    8000101c:	8ff5                	and	a5,a5,a3
    8000101e:	00f70023          	sb	a5,0(a4)
    
    struct run *r = (struct run*)page;
    r->next = pmm.freelist;
    pmm.freelist = r;
    pmm.free_pages++;
    80001022:	02093783          	ld	a5,32(s2)
    r->next = pmm.freelist;
    80001026:	01093703          	ld	a4,16(s2)
    
    release(&pmm.lock);
}
    8000102a:	7402                	ld	s0,32(sp)
    pmm.free_pages++;
    8000102c:	0785                	add	a5,a5,1 # 8000001 <_start-0x77ffffff>
    r->next = pmm.freelist;
    8000102e:	00e9b023          	sd	a4,0(s3)
    pmm.freelist = r;
    80001032:	01393823          	sd	s3,16(s2)
}
    80001036:	70a2                	ld	ra,40(sp)
    80001038:	64e2                	ld	s1,24(sp)
    8000103a:	69a2                	ld	s3,8(sp)
    pmm.free_pages++;
    8000103c:	02f93023          	sd	a5,32(s2)
    release(&pmm.lock);
    80001040:	854a                	mv	a0,s2
}
    80001042:	6942                	ld	s2,16(sp)
    80001044:	6145                	add	sp,sp,48
    release(&pmm.lock);
    80001046:	bdc5                	j	80000f36 <release>
        panic("free_page: invalid page");
    80001048:	00001517          	auipc	a0,0x1
    8000104c:	5a850513          	add	a0,a0,1448 # 800025f0 <level_names.0+0x2d8>
    80001050:	a34ff0ef          	jal	80000284 <panic>

0000000080001054 <freerange>:
    char *p = (char*)PGROUNDUP((uint64)vstart);
    80001054:	6785                	lui	a5,0x1
    80001056:	fff78713          	add	a4,a5,-1 # fff <_start-0x7ffff001>
{
    8000105a:	7179                	add	sp,sp,-48
    char *p = (char*)PGROUNDUP((uint64)vstart);
    8000105c:	953a                	add	a0,a0,a4
    8000105e:	777d                	lui	a4,0xfffff
{
    80001060:	f022                	sd	s0,32(sp)
    80001062:	ec26                	sd	s1,24(sp)
    80001064:	f406                	sd	ra,40(sp)
    80001066:	e84a                	sd	s2,16(sp)
    80001068:	e44e                	sd	s3,8(sp)
    8000106a:	e052                	sd	s4,0(sp)
    8000106c:	1800                	add	s0,sp,48
    char *p = (char*)PGROUNDUP((uint64)vstart);
    8000106e:	8d79                	and	a0,a0,a4
    for(; p + PAGE_SIZE <= (char*)vend; p += PAGE_SIZE) {
    80001070:	00f504b3          	add	s1,a0,a5
    80001074:	0095ec63          	bltu	a1,s1,8000108c <freerange+0x38>
    80001078:	892e                	mv	s2,a1
        free_page(p);
    8000107a:	7a7d                	lui	s4,0xfffff
    for(; p + PAGE_SIZE <= (char*)vend; p += PAGE_SIZE) {
    8000107c:	6985                	lui	s3,0x1
        free_page(p);
    8000107e:	01448533          	add	a0,s1,s4
    for(; p + PAGE_SIZE <= (char*)vend; p += PAGE_SIZE) {
    80001082:	94ce                	add	s1,s1,s3
        free_page(p);
    80001084:	f4bff0ef          	jal	80000fce <free_page>
    for(; p + PAGE_SIZE <= (char*)vend; p += PAGE_SIZE) {
    80001088:	fe997be3          	bgeu	s2,s1,8000107e <freerange+0x2a>
}
    8000108c:	70a2                	ld	ra,40(sp)
    8000108e:	7402                	ld	s0,32(sp)
    80001090:	64e2                	ld	s1,24(sp)
    80001092:	6942                	ld	s2,16(sp)
    80001094:	69a2                	ld	s3,8(sp)
    80001096:	6a02                	ld	s4,0(sp)
    80001098:	6145                	add	sp,sp,48
    8000109a:	8082                	ret

000000008000109c <pmm_init>:
{
    8000109c:	7179                	add	sp,sp,-48
    8000109e:	e84a                	sd	s2,16(sp)
    uint64 start = PGROUNDUP((uint64)end);
    800010a0:	75fd                	lui	a1,0xfffff
    800010a2:	00002797          	auipc	a5,0x2
    800010a6:	5ed78793          	add	a5,a5,1517 # 8000368f <stack_bottom+0x68f>
    pmm.total_pages = (end_mem - start) / PAGE_SIZE;
    800010aa:	4945                	li	s2,17
    uint64 start = PGROUNDUP((uint64)end);
    800010ac:	8fed                	and	a5,a5,a1
    pmm.total_pages = (end_mem - start) / PAGE_SIZE;
    800010ae:	096e                	sll	s2,s2,0x1b
    800010b0:	40f906b3          	sub	a3,s2,a5
    800010b4:	82b1                	srl	a3,a3,0xc
{
    800010b6:	ec26                	sd	s1,24(sp)
    uint64 start = PGROUNDUP((uint64)end);
    800010b8:	6705                	lui	a4,0x1
    uint64 bitmap_size = (pmm.total_pages + 7) / 8;
    800010ba:	00768493          	add	s1,a3,7
    uint64 start = PGROUNDUP((uint64)end);
    800010be:	fff70613          	add	a2,a4,-1 # fff <_start-0x7ffff001>
    uint64 bitmap_size = (pmm.total_pages + 7) / 8;
    800010c2:	808d                	srl	s1,s1,0x3
    start += PGROUNDUP(bitmap_size);
    800010c4:	94b2                	add	s1,s1,a2
    800010c6:	8ced                	and	s1,s1,a1
    char *p = (char*)PGROUNDUP((uint64)vstart);
    800010c8:	963e                	add	a2,a2,a5
{
    800010ca:	f022                	sd	s0,32(sp)
    800010cc:	e052                	sd	s4,0(sp)
    800010ce:	f406                	sd	ra,40(sp)
    800010d0:	e44e                	sd	s3,8(sp)
    800010d2:	1800                	add	s0,sp,48
    char *p = (char*)PGROUNDUP((uint64)vstart);
    800010d4:	94b2                	add	s1,s1,a2
    pmm.total_pages = (end_mem - start) / PAGE_SIZE;
    800010d6:	00001a17          	auipc	s4,0x1
    800010da:	58aa0a13          	add	s4,s4,1418 # 80002660 <pmm>
    char *p = (char*)PGROUNDUP((uint64)vstart);
    800010de:	8ced                	and	s1,s1,a1
    pmm.total_pages = (end_mem - start) / PAGE_SIZE;
    800010e0:	00da3c23          	sd	a3,24(s4)
    pmm.page_allocated = (uint8*)start;
    800010e4:	02fa3423          	sd	a5,40(s4)
    pmm.free_pages = 0;
    800010e8:	00001697          	auipc	a3,0x1
    800010ec:	5806bc23          	sd	zero,1432(a3) # 80002680 <pmm+0x20>
    pmm.freelist = 0;
    800010f0:	00001797          	auipc	a5,0x1
    800010f4:	5807b023          	sd	zero,1408(a5) # 80002670 <pmm+0x10>
    for(; p + PAGE_SIZE <= (char*)vend; p += PAGE_SIZE) {
    800010f8:	9726                	add	a4,a4,s1
    800010fa:	02e96863          	bltu	s2,a4,8000112a <pmm_init+0x8e>
    800010fe:	6985                	lui	s3,0x1
        free_page(p);
    80001100:	8526                	mv	a0,s1
    for(; p + PAGE_SIZE <= (char*)vend; p += PAGE_SIZE) {
    80001102:	94ce                	add	s1,s1,s3
        free_page(p);
    80001104:	ecbff0ef          	jal	80000fce <free_page>
    for(; p + PAGE_SIZE <= (char*)vend; p += PAGE_SIZE) {
    80001108:	ff249ce3          	bne	s1,s2,80001100 <pmm_init+0x64>
    cprintf("pmm: initialized, %d pages available\n", pmm.free_pages);
    8000110c:	020a3583          	ld	a1,32(s4)
}
    80001110:	7402                	ld	s0,32(sp)
    80001112:	70a2                	ld	ra,40(sp)
    80001114:	64e2                	ld	s1,24(sp)
    80001116:	6942                	ld	s2,16(sp)
    80001118:	69a2                	ld	s3,8(sp)
    8000111a:	6a02                	ld	s4,0(sp)
    cprintf("pmm: initialized, %d pages available\n", pmm.free_pages);
    8000111c:	00001517          	auipc	a0,0x1
    80001120:	4ec50513          	add	a0,a0,1260 # 80002608 <level_names.0+0x2f0>
}
    80001124:	6145                	add	sp,sp,48
    cprintf("pmm: initialized, %d pages available\n", pmm.free_pages);
    80001126:	924ff06f          	j	8000024a <cprintf>
    for(; p + PAGE_SIZE <= (char*)vend; p += PAGE_SIZE) {
    8000112a:	4581                	li	a1,0
    8000112c:	b7d5                	j	80001110 <pmm_init+0x74>

000000008000112e <alloc_pages>:

// 分配连续页面
void* alloc_pages(int n)
{
    8000112e:	7139                	add	sp,sp,-64
    80001130:	f822                	sd	s0,48(sp)
    80001132:	f426                	sd	s1,40(sp)
    80001134:	fc06                	sd	ra,56(sp)
    80001136:	f04a                	sd	s2,32(sp)
    80001138:	ec4e                	sd	s3,24(sp)
    8000113a:	e852                	sd	s4,16(sp)
    8000113c:	e456                	sd	s5,8(sp)
    8000113e:	0080                	add	s0,sp,64
    if(n <= 0) return 0;
    80001140:	4481                	li	s1,0
    80001142:	06a05163          	blez	a0,800011a4 <alloc_pages+0x76>
    80001146:	8a2a                	mv	s4,a0
    
    acquire(&pmm.lock);
    80001148:	00001517          	auipc	a0,0x1
    8000114c:	51850513          	add	a0,a0,1304 # 80002660 <pmm>
    80001150:	db1ff0ef          	jal	80000f00 <acquire>
    
    // 简单实现：多次分配单页（实际应该使用更高效的算法）
    void *result = 0;
    void **pages = (void**)alloc_page(); // 临时存储分配的页面
    80001154:	dfbff0ef          	jal	80000f4e <alloc_page>
    80001158:	8aaa                	mv	s5,a0
    
    if(pages) {
    8000115a:	cd15                	beqz	a0,80001196 <alloc_pages+0x68>
    8000115c:	89aa                	mv	s3,a0
    8000115e:	892a                	mv	s2,a0
        int i;
        for(i = 0; i < n; i++) {
    80001160:	4481                	li	s1,0
    80001162:	a029                	j	8000116c <alloc_pages+0x3e>
    80001164:	2485                	addw	s1,s1,1 # ffffffff80000001 <kernel_pagetable+0xfffffffeffffc001>
    80001166:	0921                	add	s2,s2,8
    80001168:	049a0863          	beq	s4,s1,800011b8 <alloc_pages+0x8a>
            pages[i] = alloc_page();
    8000116c:	de3ff0ef          	jal	80000f4e <alloc_page>
    80001170:	00a93023          	sd	a0,0(s2)
            if(!pages[i]) break;
    80001174:	f965                	bnez	a0,80001164 <alloc_pages+0x36>
        }
        
        if(i == n) {
    80001176:	049a0163          	beq	s4,s1,800011b8 <alloc_pages+0x8a>
            result = pages[0];
            // 确保连续性（这里简化处理）
        } else {
            // 分配失败，释放已分配的页面
            for(int j = 0; j < i; j++) {
    8000117a:	00349913          	sll	s2,s1,0x3
    8000117e:	9956                	add	s2,s2,s5
    80001180:	c881                	beqz	s1,80001190 <alloc_pages+0x62>
                free_page(pages[j]);
    80001182:	0009b503          	ld	a0,0(s3) # 1000 <_start-0x7ffff000>
            for(int j = 0; j < i; j++) {
    80001186:	09a1                	add	s3,s3,8
                free_page(pages[j]);
    80001188:	e47ff0ef          	jal	80000fce <free_page>
            for(int j = 0; j < i; j++) {
    8000118c:	ff391be3          	bne	s2,s3,80001182 <alloc_pages+0x54>
            }
            free_page(pages);
    80001190:	8556                	mv	a0,s5
    80001192:	e3dff0ef          	jal	80000fce <free_page>
    void *result = 0;
    80001196:	4481                	li	s1,0
        }
    }
    
    release(&pmm.lock);
    80001198:	00001517          	auipc	a0,0x1
    8000119c:	4c850513          	add	a0,a0,1224 # 80002660 <pmm>
    800011a0:	d97ff0ef          	jal	80000f36 <release>
    return result;
}
    800011a4:	70e2                	ld	ra,56(sp)
    800011a6:	7442                	ld	s0,48(sp)
    800011a8:	7902                	ld	s2,32(sp)
    800011aa:	69e2                	ld	s3,24(sp)
    800011ac:	6a42                	ld	s4,16(sp)
    800011ae:	6aa2                	ld	s5,8(sp)
    800011b0:	8526                	mv	a0,s1
    800011b2:	74a2                	ld	s1,40(sp)
    800011b4:	6121                	add	sp,sp,64
    800011b6:	8082                	ret
            result = pages[0];
    800011b8:	000ab483          	ld	s1,0(s5)
    800011bc:	bff1                	j	80001198 <alloc_pages+0x6a>

00000000800011be <pmm_stats>:

// 内存统计
void pmm_stats(void)
{
    800011be:	1101                	add	sp,sp,-32
    800011c0:	ec06                	sd	ra,24(sp)
    800011c2:	e822                	sd	s0,16(sp)
    800011c4:	e426                	sd	s1,8(sp)
    800011c6:	1000                	add	s0,sp,32
    acquire(&pmm.lock);
    800011c8:	00001497          	auipc	s1,0x1
    800011cc:	49848493          	add	s1,s1,1176 # 80002660 <pmm>
    800011d0:	8526                	mv	a0,s1
    800011d2:	d2fff0ef          	jal	80000f00 <acquire>
    cprintf("pmm: total pages: %d, free pages: %d\n", 
    800011d6:	7090                	ld	a2,32(s1)
    800011d8:	6c8c                	ld	a1,24(s1)
    800011da:	00001517          	auipc	a0,0x1
    800011de:	45650513          	add	a0,a0,1110 # 80002630 <level_names.0+0x318>
    800011e2:	868ff0ef          	jal	8000024a <cprintf>
            pmm.total_pages, pmm.free_pages);
    release(&pmm.lock);
    800011e6:	6442                	ld	s0,16(sp)
    800011e8:	60e2                	ld	ra,24(sp)
    release(&pmm.lock);
    800011ea:	8526                	mv	a0,s1
    800011ec:	64a2                	ld	s1,8(sp)
    800011ee:	6105                	add	sp,sp,32
    release(&pmm.lock);
    800011f0:	b399                	j	80000f36 <release>
	...
