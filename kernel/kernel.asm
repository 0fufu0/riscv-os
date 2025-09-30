
kernel.elf:     file format elf64-littleriscv


Disassembly of section .text:

0000000080000000 <_start>:
.section .text.start
.global _start
_start:
    # 1. 设置栈指针
    la sp, stack_top        # stack_top在链接脚本中定义
    80000000:	00003117          	auipc	sp,0x3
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
    80000014:	00001517          	auipc	a0,0x1
    80000018:	2ef50513          	add	a0,a0,751 # 80001303 <_bss_start>
    la a1, _end             # BSS结束地址
    8000001c:	00001597          	auipc	a1,0x1
    80000020:	2e758593          	add	a1,a1,743 # 80001303 <_bss_start>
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
    call kernel_main
    8000003a:	006000ef          	jal	80000040 <kernel_main>

000000008000003e <spin>:
spin:
    j spin                  # 主函数返回则死循环
    8000003e:	a001                	j	8000003e <spin>

0000000080000040 <kernel_main>:
    while (s[len]) len++;
    return len;
}

// 内核入口点
void kernel_main(void) {
    80000040:	7171                	add	sp,sp,-176
    80000042:	f506                	sd	ra,168(sp)
    80000044:	f122                	sd	s0,160(sp)
    80000046:	ed26                	sd	s1,152(sp)
    80000048:	1900                	add	s0,sp,176
    8000004a:	e94a                	sd	s2,144(sp)
    8000004c:	e54e                	sd	s3,136(sp)
    // 初始化硬件
    uart_init();
    8000004e:	204000ef          	jal	80000252 <uart_init>
    
    // 清屏并显示欢迎信息
    clear_screen();
    80000052:	510000ef          	jal	80000562 <clear_screen>
    set_foreground_color(2);  // 绿色
    80000056:	4509                	li	a0,2
    80000058:	5c8000ef          	jal	80000620 <set_foreground_color>
    printf("=== MyOS Kernel Booted Successfully ===\n\n");
    8000005c:	00001517          	auipc	a0,0x1
    80000060:	fa450513          	add	a0,a0,-92 # 80001000 <_etext>
    80000064:	4ce000ef          	jal	80000532 <printf>
    reset_color();
    80000068:	630000ef          	jal	80000698 <reset_color>
    
    // 测试基本输出
    printf("Testing basic printf functionality:\n");
    8000006c:	00001517          	auipc	a0,0x1
    80000070:	fc450513          	add	a0,a0,-60 # 80001030 <_etext+0x30>
    80000074:	4be000ef          	jal	80000532 <printf>
    printf("  Integer: %d\n", 42);
    80000078:	02a00593          	li	a1,42
    8000007c:	00001517          	auipc	a0,0x1
    80000080:	fdc50513          	add	a0,a0,-36 # 80001058 <_etext+0x58>
    80000084:	4ae000ef          	jal	80000532 <printf>
    printf("  Negative: %d\n", -123);
    80000088:	f8500593          	li	a1,-123
    8000008c:	00001517          	auipc	a0,0x1
    80000090:	fdc50513          	add	a0,a0,-36 # 80001068 <_etext+0x68>
    80000094:	49e000ef          	jal	80000532 <printf>
    printf("  Hex: 0x%x\n", 0xDEADBEEF);
    80000098:	deadc5b7          	lui	a1,0xdeadc
    8000009c:	eef58593          	add	a1,a1,-273 # ffffffffdeadbeef <stack_top+0xffffffff5ead8eef>
    800000a0:	00001517          	auipc	a0,0x1
    800000a4:	fd850513          	add	a0,a0,-40 # 80001078 <_etext+0x78>
    800000a8:	48a000ef          	jal	80000532 <printf>
    printf("  String: %s\n", "Hello, World!");
    800000ac:	00001597          	auipc	a1,0x1
    800000b0:	fdc58593          	add	a1,a1,-36 # 80001088 <_etext+0x88>
    800000b4:	00001517          	auipc	a0,0x1
    800000b8:	fe450513          	add	a0,a0,-28 # 80001098 <_etext+0x98>
    800000bc:	476000ef          	jal	80000532 <printf>
    printf("  Character: %c\n", 'A');
    800000c0:	04100593          	li	a1,65
    800000c4:	00001517          	auipc	a0,0x1
    800000c8:	fe450513          	add	a0,a0,-28 # 800010a8 <_etext+0xa8>
    800000cc:	466000ef          	jal	80000532 <printf>
    printf("  Pointer: %p\n", kernel_main);
    800000d0:	00000597          	auipc	a1,0x0
    800000d4:	f7058593          	add	a1,a1,-144 # 80000040 <kernel_main>
    800000d8:	00001517          	auipc	a0,0x1
    800000dc:	fe850513          	add	a0,a0,-24 # 800010c0 <_etext+0xc0>
    800000e0:	452000ef          	jal	80000532 <printf>
    
    // 测试边界情况
    printf("\nTesting edge cases:\n");
    800000e4:	00001517          	auipc	a0,0x1
    800000e8:	fec50513          	add	a0,a0,-20 # 800010d0 <_etext+0xd0>
    800000ec:	446000ef          	jal	80000532 <printf>
    printf("  Zero: %d\n", 0);
    800000f0:	4581                	li	a1,0
    800000f2:	00001517          	auipc	a0,0x1
    800000f6:	ff650513          	add	a0,a0,-10 # 800010e8 <_etext+0xe8>
    800000fa:	438000ef          	jal	80000532 <printf>
    printf("  Max int: %d\n", 2147483647);
    800000fe:	800005b7          	lui	a1,0x80000
    80000102:	fff5c593          	not	a1,a1
    80000106:	00001517          	auipc	a0,0x1
    8000010a:	ff250513          	add	a0,a0,-14 # 800010f8 <_etext+0xf8>
    8000010e:	424000ef          	jal	80000532 <printf>
    printf("  Min int: %d\n", -2147483648);
    80000112:	800005b7          	lui	a1,0x80000
    80000116:	00001517          	auipc	a0,0x1
    8000011a:	ff250513          	add	a0,a0,-14 # 80001108 <_etext+0x108>
    8000011e:	414000ef          	jal	80000532 <printf>
    printf("  NULL string: %s\n", NULL);
    80000122:	4581                	li	a1,0
    80000124:	00001517          	auipc	a0,0x1
    80000128:	ff450513          	add	a0,a0,-12 # 80001118 <_etext+0x118>
    8000012c:	406000ef          	jal	80000532 <printf>
    
    // 测试颜色
    printf("\nTesting colors:\n");
    80000130:	00001517          	auipc	a0,0x1
    80000134:	00050513          	mv	a0,a0
    80000138:	3fa000ef          	jal	80000532 <printf>
    for (int i = 0; i < 8; i++) {
    8000013c:	4481                	li	s1,0
        set_foreground_color(i);
        printf("  Color %d: Hello World!\n", i);
    8000013e:	00001997          	auipc	s3,0x1
    80000142:	00a98993          	add	s3,s3,10 # 80001148 <_etext+0x148>
    for (int i = 0; i < 8; i++) {
    80000146:	4921                	li	s2,8
        set_foreground_color(i);
    80000148:	8526                	mv	a0,s1
    8000014a:	4d6000ef          	jal	80000620 <set_foreground_color>
        printf("  Color %d: Hello World!\n", i);
    8000014e:	85a6                	mv	a1,s1
    80000150:	854e                	mv	a0,s3
    for (int i = 0; i < 8; i++) {
    80000152:	2485                	addw	s1,s1,1
        printf("  Color %d: Hello World!\n", i);
    80000154:	3de000ef          	jal	80000532 <printf>
    for (int i = 0; i < 8; i++) {
    80000158:	ff2498e3          	bne	s1,s2,80000148 <kernel_main+0x108>
    }
    reset_color();
    8000015c:	53c000ef          	jal	80000698 <reset_color>
    clear_screen();
    80000160:	402000ef          	jal	80000562 <clear_screen>

    // 测试光标定位
    printf("\nTesting cursor positioning:\n");
    80000164:	00001517          	auipc	a0,0x1
    80000168:	00450513          	add	a0,a0,4 # 80001168 <_etext+0x168>
    8000016c:	3c6000ef          	jal	80000532 <printf>
    set_cursor_position(15, 10);
    80000170:	45a9                	li	a1,10
    80000172:	453d                	li	a0,15
    80000174:	402000ef          	jal	80000576 <set_cursor_position>
    set_foreground_color(1);  // 红色
    80000178:	4505                	li	a0,1
    8000017a:	4a6000ef          	jal	80000620 <set_foreground_color>
    printf("This text is at row 15, column 10");
    8000017e:	00001517          	auipc	a0,0x1
    80000182:	00a50513          	add	a0,a0,10 # 80001188 <_etext+0x188>
    80000186:	3ac000ef          	jal	80000532 <printf>
    reset_color();
    8000018a:	50e000ef          	jal	80000698 <reset_color>
    //clear_screen();

    // 回到正常位置
    set_cursor_position(18, 0);
    8000018e:	4581                	li	a1,0
    80000190:	4549                	li	a0,18
    80000192:	3e4000ef          	jal	80000576 <set_cursor_position>
    printf("Kernel initialization complete. Ready for commands.\n");
    80000196:	00001517          	auipc	a0,0x1
    8000019a:	01a50513          	add	a0,a0,26 # 800011b0 <_etext+0x1b0>
    8000019e:	394000ef          	jal	80000532 <printf>
    printf("> ");
    800001a2:	00001517          	auipc	a0,0x1
    800001a6:	04650513          	add	a0,a0,70 # 800011e8 <_etext+0x1e8>
    800001aa:	388000ef          	jal	80000532 <printf>
    
    // 简单的命令行界面
    char input[128];
    while (1) {
        console_readline(input, sizeof(input));
        printf("You entered: %s\n", input);
    800001ae:	00001917          	auipc	s2,0x1
    800001b2:	04290913          	add	s2,s2,66 # 800011f0 <_etext+0x1f0>
        printf("> ");
    800001b6:	00001497          	auipc	s1,0x1
    800001ba:	03248493          	add	s1,s1,50 # 800011e8 <_etext+0x1e8>
        console_readline(input, sizeof(input));
    800001be:	f5040513          	add	a0,s0,-176
    800001c2:	08000593          	li	a1,128
    800001c6:	1a0000ef          	jal	80000366 <console_readline>
        printf("You entered: %s\n", input);
    800001ca:	f5040593          	add	a1,s0,-176
    800001ce:	854a                	mv	a0,s2
    800001d0:	362000ef          	jal	80000532 <printf>
        printf("> ");
    800001d4:	8526                	mv	a0,s1
    800001d6:	35c000ef          	jal	80000532 <printf>
    while (1) {
    800001da:	b7d5                	j	800001be <kernel_main+0x17e>

00000000800001dc <memcpy>:
void* memcpy(void* dest, const void* src, size_t n) {
    800001dc:	1141                	add	sp,sp,-16 # 80002ff0 <stack_bottom+0xff0>
    800001de:	e422                	sd	s0,8(sp)
    800001e0:	0800                	add	s0,sp,16
    for (size_t i = 0; i < n; i++) {
    800001e2:	00c05c63          	blez	a2,800001fa <memcpy+0x1e>
    800001e6:	87aa                	mv	a5,a0
    800001e8:	962e                	add	a2,a2,a1
        d[i] = s[i];
    800001ea:	0005c703          	lbu	a4,0(a1) # ffffffff80000000 <stack_top+0xfffffffeffffd000>
    for (size_t i = 0; i < n; i++) {
    800001ee:	0585                	add	a1,a1,1
    800001f0:	0785                	add	a5,a5,1
        d[i] = s[i];
    800001f2:	fee78fa3          	sb	a4,-1(a5)
    for (size_t i = 0; i < n; i++) {
    800001f6:	fec59ae3          	bne	a1,a2,800001ea <memcpy+0xe>
}
    800001fa:	6422                	ld	s0,8(sp)
    800001fc:	0141                	add	sp,sp,16
    800001fe:	8082                	ret

0000000080000200 <memset>:
void* memset(void* dest, int c, size_t n) {
    80000200:	1141                	add	sp,sp,-16
    80000202:	e422                	sd	s0,8(sp)
    80000204:	0800                	add	s0,sp,16
    80000206:	00a60733          	add	a4,a2,a0
    for (size_t i = 0; i < n; i++) {
    8000020a:	00c05a63          	blez	a2,8000021e <memset+0x1e>
    8000020e:	0ff5f593          	zext.b	a1,a1
    80000212:	87aa                	mv	a5,a0
        d[i] = (char)c;
    80000214:	00b78023          	sb	a1,0(a5)
    for (size_t i = 0; i < n; i++) {
    80000218:	0785                	add	a5,a5,1
    8000021a:	fee79de3          	bne	a5,a4,80000214 <memset+0x14>
}
    8000021e:	6422                	ld	s0,8(sp)
    80000220:	0141                	add	sp,sp,16
    80000222:	8082                	ret

0000000080000224 <strlen>:
size_t strlen(const char* s) {
    80000224:	1141                	add	sp,sp,-16
    80000226:	e422                	sd	s0,8(sp)
    80000228:	0800                	add	s0,sp,16
    while (s[len]) len++;
    8000022a:	00054783          	lbu	a5,0(a0)
    8000022e:	cf91                	beqz	a5,8000024a <strlen+0x26>
    80000230:	0505                	add	a0,a0,1
    80000232:	87aa                	mv	a5,a0
    80000234:	0007c703          	lbu	a4,0(a5)
    80000238:	86be                	mv	a3,a5
    8000023a:	0785                	add	a5,a5,1
    8000023c:	ff65                	bnez	a4,80000234 <strlen+0x10>
}
    8000023e:	6422                	ld	s0,8(sp)
    while (s[len]) len++;
    80000240:	40a6853b          	subw	a0,a3,a0
    80000244:	2505                	addw	a0,a0,1
}
    80000246:	0141                	add	sp,sp,16
    80000248:	8082                	ret
    8000024a:	6422                	ld	s0,8(sp)
    size_t len = 0;
    8000024c:	4501                	li	a0,0
}
    8000024e:	0141                	add	sp,sp,16
    80000250:	8082                	ret

0000000080000252 <uart_init>:
#define UART_LSR_RX_READY (1 << 0)   // 数据就绪
#define UART_LSR_TX_EMPTY (1 << 5)   // 发送器空
#define UART_LSR_TX_IDLE  (1 << 6)   // 发送器空闲

// 初始化UART
void uart_init(void) {
    80000252:	1141                	add	sp,sp,-16
    80000254:	e422                	sd	s0,8(sp)
    80000256:	0800                	add	s0,sp,16
    // 禁用中断
    *UART_REG(UART_IER) = 0x00;
    80000258:	100007b7          	lui	a5,0x10000
    8000025c:	000780a3          	sb	zero,1(a5) # 10000001 <_start-0x6fffffff>
    
    // 设置波特率 (115200)
    *UART_REG(UART_LCR) = 0x80;  // 启用DLAB
    80000260:	f8000713          	li	a4,-128
    80000264:	00e781a3          	sb	a4,3(a5)
    *UART_REG(UART_THR) = 0x01;  // 分频低字节
    80000268:	4705                	li	a4,1
    8000026a:	00e78023          	sb	a4,0(a5)
    *UART_REG(UART_IER) = 0x00;  // 分频高字节
    8000026e:	000780a3          	sb	zero,1(a5)
    
    // 8N1格式，禁用DLAB
    *UART_REG(UART_LCR) = 0x03;
    80000272:	468d                	li	a3,3
    80000274:	00d781a3          	sb	a3,3(a5)
    
    // 启用FIFO，清除它们，设置14字节阈值
    *UART_REG(UART_FCR) = 0xC7;
    80000278:	fc700693          	li	a3,-57
    8000027c:	00d78123          	sb	a3,2(a5)
    
    // 启用中断
    *UART_REG(UART_IER) = 0x01;
    80000280:	00e780a3          	sb	a4,1(a5)
}
    80000284:	6422                	ld	s0,8(sp)
    80000286:	0141                	add	sp,sp,16
    80000288:	8082                	ret

000000008000028a <uart_putc>:
static int uart_can_send(void) {
    return *UART_REG(UART_LSR) & UART_LSR_TX_IDLE;
}

// 等待并发送一个字符
void uart_putc(char c) {
    8000028a:	1141                	add	sp,sp,-16
    8000028c:	e422                	sd	s0,8(sp)
    8000028e:	0800                	add	s0,sp,16
    return *UART_REG(UART_LSR) & UART_LSR_TX_IDLE;
    80000290:	10000737          	lui	a4,0x10000
    
    // 发送字符
    *UART_REG(UART_THR) = c;
    
    // 如果是换行，还需要发送回车
    if (c == '\n') {
    80000294:	46a9                	li	a3,10
    return *UART_REG(UART_LSR) & UART_LSR_TX_IDLE;
    80000296:	00574783          	lbu	a5,5(a4) # 10000005 <_start-0x6ffffffb>
    while (!uart_can_send()) {
    8000029a:	0407f793          	and	a5,a5,64
    8000029e:	dfe5                	beqz	a5,80000296 <uart_putc+0xc>
    *UART_REG(UART_THR) = c;
    800002a0:	00a70023          	sb	a0,0(a4)
    if (c == '\n') {
    800002a4:	00d51463          	bne	a0,a3,800002ac <uart_putc+0x22>
        uart_putc('\r');
    800002a8:	4535                	li	a0,13
    while (!uart_can_send()) {
    800002aa:	b7f5                	j	80000296 <uart_putc+0xc>
    }
}
    800002ac:	6422                	ld	s0,8(sp)
    800002ae:	0141                	add	sp,sp,16
    800002b0:	8082                	ret

00000000800002b2 <uart_puts>:

// 批量发送字符串
void uart_puts(const char *str) {
    800002b2:	1141                	add	sp,sp,-16
    800002b4:	e422                	sd	s0,8(sp)
    800002b6:	0800                	add	s0,sp,16
    while (*str) {
    800002b8:	00054683          	lbu	a3,0(a0)
    800002bc:	c685                	beqz	a3,800002e4 <uart_puts+0x32>
    800002be:	85aa                	mv	a1,a0
    return *UART_REG(UART_LSR) & UART_LSR_TX_IDLE;
    800002c0:	10000737          	lui	a4,0x10000
    if (c == '\n') {
    800002c4:	4629                	li	a2,10
        uart_putc(*str++);
    800002c6:	0585                	add	a1,a1,1
    return *UART_REG(UART_LSR) & UART_LSR_TX_IDLE;
    800002c8:	00574783          	lbu	a5,5(a4) # 10000005 <_start-0x6ffffffb>
    while (!uart_can_send()) {
    800002cc:	0407f793          	and	a5,a5,64
    800002d0:	dfe5                	beqz	a5,800002c8 <uart_puts+0x16>
    *UART_REG(UART_THR) = c;
    800002d2:	00d70023          	sb	a3,0(a4)
    if (c == '\n') {
    800002d6:	00c69463          	bne	a3,a2,800002de <uart_puts+0x2c>
        uart_putc('\r');
    800002da:	46b5                	li	a3,13
    while (!uart_can_send()) {
    800002dc:	b7f5                	j	800002c8 <uart_puts+0x16>
    while (*str) {
    800002de:	0005c683          	lbu	a3,0(a1)
    800002e2:	f2f5                	bnez	a3,800002c6 <uart_puts+0x14>
    }
}
    800002e4:	6422                	ld	s0,8(sp)
    800002e6:	0141                	add	sp,sp,16
    800002e8:	8082                	ret

00000000800002ea <uart_can_recv>:

// 检查是否有数据可读
int uart_can_recv(void) {
    800002ea:	1141                	add	sp,sp,-16
    800002ec:	e422                	sd	s0,8(sp)
    800002ee:	0800                	add	s0,sp,16
    return *UART_REG(UART_LSR) & UART_LSR_RX_READY;
    800002f0:	100007b7          	lui	a5,0x10000
    800002f4:	0057c503          	lbu	a0,5(a5) # 10000005 <_start-0x6ffffffb>
}
    800002f8:	6422                	ld	s0,8(sp)
    800002fa:	8905                	and	a0,a0,1
    800002fc:	0141                	add	sp,sp,16
    800002fe:	8082                	ret

0000000080000300 <uart_getc>:

// 读取一个字符
char uart_getc(void) {
    80000300:	1141                	add	sp,sp,-16
    80000302:	e422                	sd	s0,8(sp)
    80000304:	0800                	add	s0,sp,16
    return *UART_REG(UART_LSR) & UART_LSR_RX_READY;
    80000306:	10000737          	lui	a4,0x10000
    8000030a:	00574783          	lbu	a5,5(a4) # 10000005 <_start-0x6ffffffb>
    while (!uart_can_recv()) {
    8000030e:	8b85                	and	a5,a5,1
    80000310:	dfed                	beqz	a5,8000030a <uart_getc+0xa>
        // 忙等待
    }
    return *UART_REG(UART_RHR);
}
    80000312:	6422                	ld	s0,8(sp)
    return *UART_REG(UART_RHR);
    80000314:	00074503          	lbu	a0,0(a4)
}
    80000318:	0141                	add	sp,sp,16
    8000031a:	8082                	ret

000000008000031c <console_putc>:
#include "types.h"
#include "uart.h"

// 简单的控制台输出
void console_putc(char c) {
    8000031c:	1141                	add	sp,sp,-16
    8000031e:	e422                	sd	s0,8(sp)
    80000320:	0800                	add	s0,sp,16
    uart_putc(c);
}
    80000322:	6422                	ld	s0,8(sp)
    80000324:	0141                	add	sp,sp,16
    uart_putc(c);
    80000326:	b795                	j	8000028a <uart_putc>

0000000080000328 <console_puts>:

void console_puts(const char *s) {
    80000328:	1141                	add	sp,sp,-16
    8000032a:	e422                	sd	s0,8(sp)
    8000032c:	0800                	add	s0,sp,16
    uart_puts(s);
}
    8000032e:	6422                	ld	s0,8(sp)
    80000330:	0141                	add	sp,sp,16
    uart_puts(s);
    80000332:	b741                	j	800002b2 <uart_puts>

0000000080000334 <console_write>:

void console_write(const char *buf, int n) {
    for (int i = 0; i < n; i++) {
    80000334:	02b05863          	blez	a1,80000364 <console_write+0x30>
void console_write(const char *buf, int n) {
    80000338:	1101                	add	sp,sp,-32
    8000033a:	e822                	sd	s0,16(sp)
    8000033c:	e426                	sd	s1,8(sp)
    8000033e:	e04a                	sd	s2,0(sp)
    80000340:	ec06                	sd	ra,24(sp)
    80000342:	1000                	add	s0,sp,32
    80000344:	84aa                	mv	s1,a0
    80000346:	00b50933          	add	s2,a0,a1
    uart_putc(c);
    8000034a:	0004c503          	lbu	a0,0(s1)
    for (int i = 0; i < n; i++) {
    8000034e:	0485                	add	s1,s1,1
    uart_putc(c);
    80000350:	f3bff0ef          	jal	8000028a <uart_putc>
    for (int i = 0; i < n; i++) {
    80000354:	ff249be3          	bne	s1,s2,8000034a <console_write+0x16>
        console_putc(buf[i]);
    }
}
    80000358:	60e2                	ld	ra,24(sp)
    8000035a:	6442                	ld	s0,16(sp)
    8000035c:	64a2                	ld	s1,8(sp)
    8000035e:	6902                	ld	s2,0(sp)
    80000360:	6105                	add	sp,sp,32
    80000362:	8082                	ret
    80000364:	8082                	ret

0000000080000366 <console_readline>:

// 读取一行输入（简单的行编辑）
void console_readline(char *buf, int max_len) {
    80000366:	711d                	add	sp,sp,-96
    80000368:	e8a2                	sd	s0,80(sp)
    8000036a:	e4a6                	sd	s1,72(sp)
    8000036c:	e0ca                	sd	s2,64(sp)
    8000036e:	fc4e                	sd	s3,56(sp)
    80000370:	f852                	sd	s4,48(sp)
    80000372:	f456                	sd	s5,40(sp)
    80000374:	f05a                	sd	s6,32(sp)
    80000376:	ec5e                	sd	s7,24(sp)
    80000378:	e862                	sd	s8,16(sp)
    8000037a:	e466                	sd	s9,8(sp)
    8000037c:	ec86                	sd	ra,88(sp)
    8000037e:	e06a                	sd	s10,0(sp)
    80000380:	1080                	add	s0,sp,96
    80000382:	8aaa                	mv	s5,a0
    int pos = 0;
    80000384:	4481                	li	s1,0
    
    while (1) {
        c = uart_getc();
        
        // 回车键结束输入
        if (c == '\r' || c == '\n') {
    80000386:	4935                	li	s2,13
    80000388:	49a9                	li	s3,10
            buf[pos] = '\0';
            return;
        }
        
        // 退格键处理
        if (c == '\b' || c == 127) {
    8000038a:	4a21                	li	s4,8
    uart_puts(s);
    8000038c:	00001c17          	auipc	s8,0x1
    80000390:	e7cc0c13          	add	s8,s8,-388 # 80001208 <_etext+0x208>
        if (c == '\b' || c == 127) {
    80000394:	07f00b93          	li	s7,127
            }
            continue;
        }
        
        // 普通字符
        if (pos < max_len - 1 && c >= 32 && c <= 126) {
    80000398:	fff58b1b          	addw	s6,a1,-1
    8000039c:	05e00c93          	li	s9,94
        c = uart_getc();
    800003a0:	f61ff0ef          	jal	80000300 <uart_getc>
        if (c == '\r' || c == '\n') {
    800003a4:	03250d63          	beq	a0,s2,800003de <console_readline+0x78>
    800003a8:	03350b63          	beq	a0,s3,800003de <console_readline+0x78>
        if (c == '\b' || c == 127) {
    800003ac:	05450d63          	beq	a0,s4,80000406 <console_readline+0xa0>
    800003b0:	05750b63          	beq	a0,s7,80000406 <console_readline+0xa0>
        if (pos < max_len - 1 && c >= 32 && c <= 126) {
    800003b4:	fe05071b          	addw	a4,a0,-32
    800003b8:	0ff77713          	zext.b	a4,a4
    800003bc:	ff64d2e3          	bge	s1,s6,800003a0 <console_readline+0x3a>
            buf[pos++] = c;
    800003c0:	009a86b3          	add	a3,s5,s1
    800003c4:	00148d1b          	addw	s10,s1,1
        if (pos < max_len - 1 && c >= 32 && c <= 126) {
    800003c8:	fcecece3          	bltu	s9,a4,800003a0 <console_readline+0x3a>
            buf[pos++] = c;
    800003cc:	00a68023          	sb	a0,0(a3)
    uart_putc(c);
    800003d0:	ebbff0ef          	jal	8000028a <uart_putc>
            buf[pos++] = c;
    800003d4:	84ea                	mv	s1,s10
        c = uart_getc();
    800003d6:	f2bff0ef          	jal	80000300 <uart_getc>
        if (c == '\r' || c == '\n') {
    800003da:	fd2517e3          	bne	a0,s2,800003a8 <console_readline+0x42>
            buf[pos] = '\0';
    800003de:	9aa6                	add	s5,s5,s1
    uart_putc(c);
    800003e0:	4529                	li	a0,10
    800003e2:	ea9ff0ef          	jal	8000028a <uart_putc>
            buf[pos] = '\0';
    800003e6:	000a8023          	sb	zero,0(s5)
            console_putc(c);
        }
    }
}
    800003ea:	60e6                	ld	ra,88(sp)
    800003ec:	6446                	ld	s0,80(sp)
    800003ee:	64a6                	ld	s1,72(sp)
    800003f0:	6906                	ld	s2,64(sp)
    800003f2:	79e2                	ld	s3,56(sp)
    800003f4:	7a42                	ld	s4,48(sp)
    800003f6:	7aa2                	ld	s5,40(sp)
    800003f8:	7b02                	ld	s6,32(sp)
    800003fa:	6be2                	ld	s7,24(sp)
    800003fc:	6c42                	ld	s8,16(sp)
    800003fe:	6ca2                	ld	s9,8(sp)
    80000400:	6d02                	ld	s10,0(sp)
    80000402:	6125                	add	sp,sp,96
    80000404:	8082                	ret
    uart_puts(s);
    80000406:	8562                	mv	a0,s8
            if (pos > 0) {
    80000408:	dcc1                	beqz	s1,800003a0 <console_readline+0x3a>
                pos--;
    8000040a:	34fd                	addw	s1,s1,-1
    uart_puts(s);
    8000040c:	ea7ff0ef          	jal	800002b2 <uart_puts>
}
    80000410:	bf41                	j	800003a0 <console_readline+0x3a>

0000000080000412 <vprintf>:
#include "stdarg.h"
#include "console.h"
#include "number.h"

// 简单的格式化输出实现
int vprintf(const char *fmt, va_list ap) {
    80000412:	715d                	add	sp,sp,-80
    80000414:	e0a2                	sd	s0,64(sp)
    80000416:	f84a                	sd	s2,48(sp)
    80000418:	e486                	sd	ra,72(sp)
    8000041a:	fc26                	sd	s1,56(sp)
    8000041c:	f44e                	sd	s3,40(sp)
    8000041e:	f052                	sd	s4,32(sp)
    80000420:	ec56                	sd	s5,24(sp)
    80000422:	e85a                	sd	s6,16(sp)
    80000424:	e45e                	sd	s7,8(sp)
    80000426:	e062                	sd	s8,0(sp)
    80000428:	0880                	add	s0,sp,80
    8000042a:	892a                	mv	s2,a0
    int chars_printed = 0;
    
    for (int i = 0; fmt[i]; i++) {
    8000042c:	00054503          	lbu	a0,0(a0)
    80000430:	0e050f63          	beqz	a0,8000052e <vprintf+0x11c>
    80000434:	84ae                	mv	s1,a1
    80000436:	4b81                	li	s7,0
    int chars_printed = 0;
    80000438:	4a01                	li	s4,0
        if (fmt[i] == '%') {
    8000043a:	02500993          	li	s3,37
            i++;  // 跳过 '%'
            
            switch (fmt[i]) {
    8000043e:	02000b13          	li	s6,32
    80000442:	00001a97          	auipc	s5,0x1
    80000446:	dd6a8a93          	add	s5,s5,-554 # 80001218 <_etext+0x218>
        if (fmt[i] == '%') {
    8000044a:	03351463          	bne	a0,s3,80000472 <vprintf+0x60>
            i++;  // 跳过 '%'
    8000044e:	2b85                	addw	s7,s7,1
            switch (fmt[i]) {
    80000450:	01790c33          	add	s8,s2,s7
    80000454:	000c4783          	lbu	a5,0(s8)
    80000458:	0d378063          	beq	a5,s3,80000518 <vprintf+0x106>
    8000045c:	fa87879b          	addw	a5,a5,-88
    80000460:	0ff7f793          	zext.b	a5,a5
    80000464:	02fb6d63          	bltu	s6,a5,8000049e <vprintf+0x8c>
    80000468:	078a                	sll	a5,a5,0x2
    8000046a:	97d6                	add	a5,a5,s5
    8000046c:	439c                	lw	a5,0(a5)
    8000046e:	97d6                	add	a5,a5,s5
    80000470:	8782                	jr	a5
                    chars_printed += 2;
                    break;
                }
            }
        } else {
            console_putc(fmt[i]);
    80000472:	eabff0ef          	jal	8000031c <console_putc>
            chars_printed++;
    80000476:	2a05                	addw	s4,s4,1
    for (int i = 0; fmt[i]; i++) {
    80000478:	2b85                	addw	s7,s7,1
    8000047a:	017907b3          	add	a5,s2,s7
    8000047e:	0007c503          	lbu	a0,0(a5)
    80000482:	f561                	bnez	a0,8000044a <vprintf+0x38>
        }
    }
    
    return chars_printed;
}
    80000484:	60a6                	ld	ra,72(sp)
    80000486:	6406                	ld	s0,64(sp)
    80000488:	74e2                	ld	s1,56(sp)
    8000048a:	7942                	ld	s2,48(sp)
    8000048c:	79a2                	ld	s3,40(sp)
    8000048e:	6ae2                	ld	s5,24(sp)
    80000490:	6b42                	ld	s6,16(sp)
    80000492:	6ba2                	ld	s7,8(sp)
    80000494:	6c02                	ld	s8,0(sp)
    80000496:	8552                	mv	a0,s4
    80000498:	7a02                	ld	s4,32(sp)
    8000049a:	6161                	add	sp,sp,80
    8000049c:	8082                	ret
                    console_putc('%');
    8000049e:	02500513          	li	a0,37
    800004a2:	e7bff0ef          	jal	8000031c <console_putc>
                    console_putc(fmt[i]);
    800004a6:	000c4503          	lbu	a0,0(s8)
                    chars_printed += 2;
    800004aa:	2a09                	addw	s4,s4,2
                    console_putc(fmt[i]);
    800004ac:	e71ff0ef          	jal	8000031c <console_putc>
                    break;
    800004b0:	b7e1                	j	80000478 <vprintf+0x66>
                    print_int(num);
    800004b2:	4088                	lw	a0,0(s1)
                    int num = va_arg(ap, int);
    800004b4:	04a1                	add	s1,s1,8
                    print_int(num);
    800004b6:	21a000ef          	jal	800006d0 <print_int>
                    break;
    800004ba:	bf7d                	j	80000478 <vprintf+0x66>
                    print_uint(num, 8, 1);
    800004bc:	4088                	lw	a0,0(s1)
    800004be:	4605                	li	a2,1
    800004c0:	45a1                	li	a1,8
                    unsigned int num = va_arg(ap, unsigned int);
    800004c2:	04a1                	add	s1,s1,8
                    print_uint(num, 8, 1);
    800004c4:	2f8000ef          	jal	800007bc <print_uint>
                    break;
    800004c8:	bf45                	j	80000478 <vprintf+0x66>
                    console_putc(c);
    800004ca:	0004c503          	lbu	a0,0(s1)
                    chars_printed++;
    800004ce:	2a05                	addw	s4,s4,1
                    char c = (char)va_arg(ap, int);
    800004d0:	04a1                	add	s1,s1,8
                    console_putc(c);
    800004d2:	e4bff0ef          	jal	8000031c <console_putc>
                    break;
    800004d6:	b74d                	j	80000478 <vprintf+0x66>
                    print_uint(num, 16, 1);
    800004d8:	4088                	lw	a0,0(s1)
    800004da:	4605                	li	a2,1
    800004dc:	45c1                	li	a1,16
                    unsigned int num = va_arg(ap, unsigned int);
    800004de:	04a1                	add	s1,s1,8
                    print_uint(num, 16, 1);
    800004e0:	2dc000ef          	jal	800007bc <print_uint>
                    break;
    800004e4:	bf51                	j	80000478 <vprintf+0x66>
                    print_uint(num, 16, 0);
    800004e6:	4088                	lw	a0,0(s1)
    800004e8:	4601                	li	a2,0
    800004ea:	45c1                	li	a1,16
                    unsigned int num = va_arg(ap, unsigned int);
    800004ec:	04a1                	add	s1,s1,8
                    print_uint(num, 16, 0);
    800004ee:	2ce000ef          	jal	800007bc <print_uint>
                    break;
    800004f2:	b759                	j	80000478 <vprintf+0x66>
                    print_uint(num, 10, 1);
    800004f4:	4088                	lw	a0,0(s1)
    800004f6:	4605                	li	a2,1
    800004f8:	45a9                	li	a1,10
                    unsigned int num = va_arg(ap, unsigned int);
    800004fa:	04a1                	add	s1,s1,8
                    print_uint(num, 10, 1);
    800004fc:	2c0000ef          	jal	800007bc <print_uint>
                    break;
    80000500:	bfa5                	j	80000478 <vprintf+0x66>
                    char *str = va_arg(ap, char*);
    80000502:	6088                	ld	a0,0(s1)
    80000504:	04a1                	add	s1,s1,8
                    if (!str) str = "(null)";
    80000506:	cd19                	beqz	a0,80000524 <vprintf+0x112>
                    console_puts(str);
    80000508:	e21ff0ef          	jal	80000328 <console_puts>
                    break;
    8000050c:	b7b5                	j	80000478 <vprintf+0x66>
                    print_pointer((uintptr_t)ptr);
    8000050e:	4088                	lw	a0,0(s1)
                    void *ptr = va_arg(ap, void*);
    80000510:	04a1                	add	s1,s1,8
                    print_pointer((uintptr_t)ptr);
    80000512:	346000ef          	jal	80000858 <print_pointer>
                    break;
    80000516:	b78d                	j	80000478 <vprintf+0x66>
                    console_putc('%');
    80000518:	02500513          	li	a0,37
    8000051c:	e01ff0ef          	jal	8000031c <console_putc>
                    chars_printed++;
    80000520:	2a05                	addw	s4,s4,1
                    break;
    80000522:	bf99                	j	80000478 <vprintf+0x66>
                    if (!str) str = "(null)";
    80000524:	00001517          	auipc	a0,0x1
    80000528:	cec50513          	add	a0,a0,-788 # 80001210 <_etext+0x210>
    8000052c:	bff1                	j	80000508 <vprintf+0xf6>
    int chars_printed = 0;
    8000052e:	4a01                	li	s4,0
    80000530:	bf91                	j	80000484 <vprintf+0x72>

0000000080000532 <printf>:

int printf(const char *fmt, ...) {
    80000532:	711d                	add	sp,sp,-96
    80000534:	e822                	sd	s0,16(sp)
    80000536:	ec06                	sd	ra,24(sp)
    80000538:	1000                	add	s0,sp,32
    va_list ap;
    va_start(ap, fmt);
    8000053a:	00840313          	add	t1,s0,8
int printf(const char *fmt, ...) {
    8000053e:	e40c                	sd	a1,8(s0)
    80000540:	e810                	sd	a2,16(s0)
    80000542:	ec14                	sd	a3,24(s0)
    80000544:	f018                	sd	a4,32(s0)
    80000546:	f41c                	sd	a5,40(s0)
    80000548:	03043823          	sd	a6,48(s0)
    8000054c:	03143c23          	sd	a7,56(s0)
    int result = vprintf(fmt, ap);
    80000550:	859a                	mv	a1,t1
    va_start(ap, fmt);
    80000552:	fe643423          	sd	t1,-24(s0)
    int result = vprintf(fmt, ap);
    80000556:	ebdff0ef          	jal	80000412 <vprintf>
    va_end(ap);
    return result;
}
    8000055a:	60e2                	ld	ra,24(sp)
    8000055c:	6442                	ld	s0,16(sp)
    8000055e:	6125                	add	sp,sp,96
    80000560:	8082                	ret

0000000080000562 <clear_screen>:
#include "console.h"

// ANSI转义序列支持
void clear_screen(void) {
    80000562:	1141                	add	sp,sp,-16
    80000564:	e422                	sd	s0,8(sp)
    80000566:	0800                	add	s0,sp,16
    // ESC[2J - 清除整个屏幕
    // ESC[H - 光标移动到左上角
    console_puts("\033[2J\033[H");
}
    80000568:	6422                	ld	s0,8(sp)
    console_puts("\033[2J\033[H");
    8000056a:	00001517          	auipc	a0,0x1
    8000056e:	d3650513          	add	a0,a0,-714 # 800012a0 <_etext+0x2a0>
}
    80000572:	0141                	add	sp,sp,16
    console_puts("\033[2J\033[H");
    80000574:	bb55                	j	80000328 <console_puts>

0000000080000576 <set_cursor_position>:

void set_cursor_position(int row, int col) {
    80000576:	1101                	add	sp,sp,-32
    80000578:	e822                	sd	s0,16(sp)
    8000057a:	ec06                	sd	ra,24(sp)
    8000057c:	1000                	add	s0,sp,32
    char buf[16];
    int len = 0;
    
    buf[len++] = '\033';
    8000057e:	6799                	lui	a5,0x6
    80000580:	b1b78793          	add	a5,a5,-1253 # 5b1b <_start-0x7fffa4e5>
    80000584:	fef41023          	sh	a5,-32(s0)
    buf[len++] = '[';
    
    // 行号
    if (row >= 10) {
    80000588:	47a5                	li	a5,9
    8000058a:	08a7d763          	bge	a5,a0,80000618 <set_cursor_position+0xa2>
        buf[len++] = '0' + (row / 10);
    8000058e:	47a9                	li	a5,10
    80000590:	02f547bb          	divw	a5,a0,a5
    80000594:	4715                	li	a4,5
    80000596:	4691                	li	a3,4
    80000598:	480d                	li	a6,3
    8000059a:	0307879b          	addw	a5,a5,48
    8000059e:	fef40123          	sb	a5,-30(s0)
    }
    buf[len++] = '0' + (row % 10);
    800005a2:	47a9                	li	a5,10
    800005a4:	02f5653b          	remw	a0,a0,a5
    800005a8:	ff080613          	add	a2,a6,-16
    800005ac:	9622                	add	a2,a2,s0
    buf[len++] = ';';
    800005ae:	16c1                	add	a3,a3,-16
    800005b0:	96a2                	add	a3,a3,s0
    
    // 列号
    if (col >= 10) {
    800005b2:	48a5                	li	a7,9
    buf[len++] = '0' + (row % 10);
    800005b4:	0305051b          	addw	a0,a0,48
    800005b8:	fea60823          	sb	a0,-16(a2)
    buf[len++] = ';';
    800005bc:	03b00613          	li	a2,59
    800005c0:	fec68823          	sb	a2,-16(a3)
    if (col >= 10) {
    800005c4:	00b8dd63          	bge	a7,a1,800005de <set_cursor_position+0x68>
        buf[len++] = '0' + (col / 10);
    800005c8:	02f5c7bb          	divw	a5,a1,a5
    800005cc:	1741                	add	a4,a4,-16
    800005ce:	008706b3          	add	a3,a4,s0
    800005d2:	00380713          	add	a4,a6,3
    800005d6:	0307879b          	addw	a5,a5,48
    800005da:	fef68823          	sb	a5,-16(a3)
    }
    buf[len++] = '0' + (col % 10);
    800005de:	47a9                	li	a5,10
    800005e0:	02f5e7bb          	remw	a5,a1,a5
    800005e4:	ff070693          	add	a3,a4,-16
    800005e8:	00868633          	add	a2,a3,s0
    buf[len++] = 'H';
    800005ec:	0017069b          	addw	a3,a4,1
    800005f0:	16c1                	add	a3,a3,-16
    800005f2:	96a2                	add	a3,a3,s0
    
    console_write(buf, len);
    800005f4:	fe040513          	add	a0,s0,-32
    800005f8:	0027059b          	addw	a1,a4,2
    buf[len++] = '0' + (col % 10);
    800005fc:	0307879b          	addw	a5,a5,48
    80000600:	fef60823          	sb	a5,-16(a2)
    buf[len++] = 'H';
    80000604:	04800793          	li	a5,72
    80000608:	fef68823          	sb	a5,-16(a3)
    console_write(buf, len);
    8000060c:	d29ff0ef          	jal	80000334 <console_write>
}
    80000610:	60e2                	ld	ra,24(sp)
    80000612:	6442                	ld	s0,16(sp)
    80000614:	6105                	add	sp,sp,32
    80000616:	8082                	ret
    80000618:	4711                	li	a4,4
    8000061a:	468d                	li	a3,3
    buf[len++] = '[';
    8000061c:	4809                	li	a6,2
    8000061e:	b751                	j	800005a2 <set_cursor_position+0x2c>

0000000080000620 <set_foreground_color>:

void set_foreground_color(int color) {
    80000620:	1101                	add	sp,sp,-32
    80000622:	e822                	sd	s0,16(sp)
    80000624:	ec06                	sd	ra,24(sp)
    80000626:	1000                	add	s0,sp,32
    char buf[8];
    int len = 0;
    
    buf[len++] = '\033';
    80000628:	6719                	lui	a4,0x6
    buf[len++] = '[';
    buf[len++] = '3';
    buf[len++] = '0' + color;
    8000062a:	0305079b          	addw	a5,a0,48
    buf[len++] = '\033';
    8000062e:	b1b70713          	add	a4,a4,-1253 # 5b1b <_start-0x7fffa4e5>
    80000632:	fee41423          	sh	a4,-24(s0)
    buf[len++] = '0' + color;
    80000636:	fef405a3          	sb	a5,-21(s0)
    buf[len++] = 'm';
    
    console_write(buf, len);
    8000063a:	fe840513          	add	a0,s0,-24
    buf[len++] = '3';
    8000063e:	03300713          	li	a4,51
    buf[len++] = 'm';
    80000642:	06d00793          	li	a5,109
    console_write(buf, len);
    80000646:	4595                	li	a1,5
    buf[len++] = '3';
    80000648:	fee40523          	sb	a4,-22(s0)
    buf[len++] = 'm';
    8000064c:	fef40623          	sb	a5,-20(s0)
    console_write(buf, len);
    80000650:	ce5ff0ef          	jal	80000334 <console_write>
}
    80000654:	60e2                	ld	ra,24(sp)
    80000656:	6442                	ld	s0,16(sp)
    80000658:	6105                	add	sp,sp,32
    8000065a:	8082                	ret

000000008000065c <set_background_color>:

void set_background_color(int color) {
    8000065c:	1101                	add	sp,sp,-32
    8000065e:	e822                	sd	s0,16(sp)
    80000660:	ec06                	sd	ra,24(sp)
    80000662:	1000                	add	s0,sp,32
    char buf[8];
    int len = 0;
    
    buf[len++] = '\033';
    80000664:	6719                	lui	a4,0x6
    buf[len++] = '[';
    buf[len++] = '4';
    buf[len++] = '0' + color;
    80000666:	0305079b          	addw	a5,a0,48
    buf[len++] = '\033';
    8000066a:	b1b70713          	add	a4,a4,-1253 # 5b1b <_start-0x7fffa4e5>
    8000066e:	fee41423          	sh	a4,-24(s0)
    buf[len++] = '0' + color;
    80000672:	fef405a3          	sb	a5,-21(s0)
    buf[len++] = 'm';
    
    console_write(buf, len);
    80000676:	fe840513          	add	a0,s0,-24
    buf[len++] = '4';
    8000067a:	03400713          	li	a4,52
    buf[len++] = 'm';
    8000067e:	06d00793          	li	a5,109
    console_write(buf, len);
    80000682:	4595                	li	a1,5
    buf[len++] = '4';
    80000684:	fee40523          	sb	a4,-22(s0)
    buf[len++] = 'm';
    80000688:	fef40623          	sb	a5,-20(s0)
    console_write(buf, len);
    8000068c:	ca9ff0ef          	jal	80000334 <console_write>
}
    80000690:	60e2                	ld	ra,24(sp)
    80000692:	6442                	ld	s0,16(sp)
    80000694:	6105                	add	sp,sp,32
    80000696:	8082                	ret

0000000080000698 <reset_color>:

void reset_color(void) {
    80000698:	1141                	add	sp,sp,-16
    8000069a:	e422                	sd	s0,8(sp)
    8000069c:	0800                	add	s0,sp,16
    console_puts("\033[0m");
}
    8000069e:	6422                	ld	s0,8(sp)
    console_puts("\033[0m");
    800006a0:	00001517          	auipc	a0,0x1
    800006a4:	c0850513          	add	a0,a0,-1016 # 800012a8 <_etext+0x2a8>
}
    800006a8:	0141                	add	sp,sp,16
    console_puts("\033[0m");
    800006aa:	b9bd                	j	80000328 <console_puts>

00000000800006ac <clear_line>:

void clear_line(void) {
    800006ac:	1141                	add	sp,sp,-16
    800006ae:	e022                	sd	s0,0(sp)
    800006b0:	e406                	sd	ra,8(sp)
    800006b2:	0800                	add	s0,sp,16
    console_puts("\033[2K");  // 清除整行
    800006b4:	00001517          	auipc	a0,0x1
    800006b8:	bfc50513          	add	a0,a0,-1028 # 800012b0 <_etext+0x2b0>
    800006bc:	c6dff0ef          	jal	80000328 <console_puts>
    console_puts("\033[0G");  // 光标移动到行首
}
    800006c0:	6402                	ld	s0,0(sp)
    800006c2:	60a2                	ld	ra,8(sp)
    console_puts("\033[0G");  // 光标移动到行首
    800006c4:	00001517          	auipc	a0,0x1
    800006c8:	bf450513          	add	a0,a0,-1036 # 800012b8 <_etext+0x2b8>
}
    800006cc:	0141                	add	sp,sp,16
    console_puts("\033[0G");  // 光标移动到行首
    800006ce:	b9a9                	j	80000328 <console_puts>

00000000800006d0 <print_int>:
    
    return i;
}

// 输出数字到控制台
void print_int(int32 num) {
    800006d0:	7179                	add	sp,sp,-48
    800006d2:	f022                	sd	s0,32(sp)
    800006d4:	f406                	sd	ra,40(sp)
    800006d6:	1800                	add	s0,sp,48
    if (num == -2147483648) {
    800006d8:	800007b7          	lui	a5,0x80000
    800006dc:	0af50063          	beq	a0,a5,8000077c <print_int+0xac>
    800006e0:	872a                	mv	a4,a0
    if (num < 0) {
    800006e2:	02054063          	bltz	a0,80000702 <print_int+0x32>
    if (num == 0) {
    800006e6:	e561                	bnez	a0,800007ae <print_int+0xde>
        buf[i++] = '0';
    800006e8:	03000793          	li	a5,48
    800006ec:	fcf40823          	sb	a5,-48(s0)
    800006f0:	4585                	li	a1,1
    800006f2:	fd040513          	add	a0,s0,-48
    char buf[32];
    int len = itoa_dec(num, buf);
    console_write(buf, len);
    800006f6:	c3fff0ef          	jal	80000334 <console_write>
}
    800006fa:	70a2                	ld	ra,40(sp)
    800006fc:	7402                	ld	s0,32(sp)
    800006fe:	6145                	add	sp,sp,48
    80000700:	8082                	ret
        num = -num;
    80000702:	40a0073b          	negw	a4,a0
        is_negative = 1;
    80000706:	4e05                	li	t3,1
    80000708:	fd040513          	add	a0,s0,-48
    8000070c:	87aa                	mv	a5,a0
    int is_negative = 0;
    8000070e:	882a                	mv	a6,a0
    int i = 0;
    80000710:	4581                	li	a1,0
            buf[i++] = '0' + (num % 10);
    80000712:	48a9                	li	a7,10
    80000714:	031766bb          	remw	a3,a4,a7
        while (num > 0) {
    80000718:	0805                	add	a6,a6,1
            buf[i++] = '0' + (num % 10);
    8000071a:	0015831b          	addw	t1,a1,1
    8000071e:	862e                	mv	a2,a1
    80000720:	0003059b          	sext.w	a1,t1
            num /= 10;
    80000724:	0317473b          	divw	a4,a4,a7
            buf[i++] = '0' + (num % 10);
    80000728:	0306869b          	addw	a3,a3,48
    8000072c:	fed80fa3          	sb	a3,-1(a6)
        while (num > 0) {
    80000730:	f375                	bnez	a4,80000714 <print_int+0x44>
    if (is_negative) {
    80000732:	080e0063          	beqz	t3,800007b2 <print_int+0xe2>
        buf[i++] = '-';
    80000736:	ff058713          	add	a4,a1,-16
    8000073a:	2609                	addw	a2,a2,2
    8000073c:	9722                	add	a4,a4,s0
    8000073e:	02d00693          	li	a3,45
    80000742:	0006059b          	sext.w	a1,a2
    80000746:	fed70023          	sb	a3,-32(a4)
    for (int j = 0; j < i / 2; j++) {
    8000074a:	4016561b          	sraw	a2,a2,0x1
    8000074e:	fff58713          	add	a4,a1,-1
    80000752:	972a                	add	a4,a4,a0
    80000754:	00c50833          	add	a6,a0,a2
        buf[j] = buf[i - j - 1];
    80000758:	00074603          	lbu	a2,0(a4)
        char temp = buf[j];
    8000075c:	0007c683          	lbu	a3,0(a5) # ffffffff80000000 <stack_top+0xfffffffeffffd000>
    for (int j = 0; j < i / 2; j++) {
    80000760:	0785                	add	a5,a5,1
    80000762:	177d                	add	a4,a4,-1
        buf[j] = buf[i - j - 1];
    80000764:	fec78fa3          	sb	a2,-1(a5)
        buf[i - j - 1] = temp;
    80000768:	00d700a3          	sb	a3,1(a4)
    for (int j = 0; j < i / 2; j++) {
    8000076c:	ff0796e3          	bne	a5,a6,80000758 <print_int+0x88>
    console_write(buf, len);
    80000770:	bc5ff0ef          	jal	80000334 <console_write>
}
    80000774:	70a2                	ld	ra,40(sp)
    80000776:	7402                	ld	s0,32(sp)
    80000778:	6145                	add	sp,sp,48
    8000077a:	8082                	ret
    8000077c:	fd040513          	add	a0,s0,-48
    80000780:	00001697          	auipc	a3,0x1
    80000784:	b4168693          	add	a3,a3,-1215 # 800012c1 <_etext+0x2c1>
    if (num == -2147483648) {
    80000788:	87aa                	mv	a5,a0
        while (min_str[j] != '\0') {
    8000078a:	02d00713          	li	a4,45
            buf[i++] = min_str[j++];
    8000078e:	00e78023          	sb	a4,0(a5)
        while (min_str[j] != '\0') {
    80000792:	0006c703          	lbu	a4,0(a3)
    80000796:	85be                	mv	a1,a5
    80000798:	0685                	add	a3,a3,1
    8000079a:	0785                	add	a5,a5,1
    8000079c:	fb6d                	bnez	a4,8000078e <print_int+0xbe>
            buf[i++] = min_str[j++];
    8000079e:	9d89                	subw	a1,a1,a0
    800007a0:	2585                	addw	a1,a1,1
    console_write(buf, len);
    800007a2:	b93ff0ef          	jal	80000334 <console_write>
}
    800007a6:	70a2                	ld	ra,40(sp)
    800007a8:	7402                	ld	s0,32(sp)
    800007aa:	6145                	add	sp,sp,48
    800007ac:	8082                	ret
    int is_negative = 0;
    800007ae:	4e01                	li	t3,0
    800007b0:	bfa1                	j	80000708 <print_int+0x38>
    for (int j = 0; j < i / 2; j++) {
    800007b2:	4013561b          	sraw	a2,t1,0x1
    800007b6:	fe41                	bnez	a2,8000074e <print_int+0x7e>
            buf[i++] = '0' + (num % 10);
    800007b8:	4585                	li	a1,1
    800007ba:	bf35                	j	800006f6 <print_int+0x26>

00000000800007bc <print_uint>:

void print_uint(uint32 num, uint32 base, int uppercase) {
    800007bc:	7179                	add	sp,sp,-48
    800007be:	f022                	sd	s0,32(sp)
    800007c0:	f406                	sd	ra,40(sp)
    800007c2:	1800                	add	s0,sp,48
    800007c4:	86aa                	mv	a3,a0
    const char *digits = uppercase ? hex_digits_upper : hex_digits_lower;
    800007c6:	00001317          	auipc	t1,0x1
    800007ca:	b0a30313          	add	t1,t1,-1270 # 800012d0 <_etext+0x2d0>
    800007ce:	e609                	bnez	a2,800007d8 <print_uint+0x1c>
    800007d0:	00001317          	auipc	t1,0x1
    800007d4:	b1830313          	add	t1,t1,-1256 # 800012e8 <_etext+0x2e8>
    if (num == 0) {
    800007d8:	ee91                	bnez	a3,800007f4 <print_uint+0x38>
        buf[i++] = '0';
    800007da:	03000793          	li	a5,48
    800007de:	fcf40823          	sb	a5,-48(s0)
    800007e2:	4585                	li	a1,1
    800007e4:	fd040513          	add	a0,s0,-48
    char buf[32];
    int len = utoa_base(num, base, uppercase, buf);
    console_write(buf, len);
    800007e8:	b4dff0ef          	jal	80000334 <console_write>
}
    800007ec:	70a2                	ld	ra,40(sp)
    800007ee:	7402                	ld	s0,32(sp)
    800007f0:	6145                	add	sp,sp,48
    800007f2:	8082                	ret
    800007f4:	fd040513          	add	a0,s0,-48
    800007f8:	87aa                	mv	a5,a0
    if (num == 0) {
    800007fa:	862a                	mv	a2,a0
            buf[i++] = digits[num % base];
    800007fc:	02b6f73b          	remuw	a4,a3,a1
    80000800:	8832                	mv	a6,a2
        while (num > 0) {
    80000802:	0605                	add	a2,a2,1
    80000804:	0006889b          	sext.w	a7,a3
            buf[i++] = digits[num % base];
    80000808:	1702                	sll	a4,a4,0x20
    8000080a:	9301                	srl	a4,a4,0x20
    8000080c:	971a                	add	a4,a4,t1
    8000080e:	00074703          	lbu	a4,0(a4)
            num /= base;
    80000812:	02b6d6bb          	divuw	a3,a3,a1
            buf[i++] = digits[num % base];
    80000816:	fee60fa3          	sb	a4,-1(a2)
        while (num > 0) {
    8000081a:	feb8f1e3          	bgeu	a7,a1,800007fc <print_uint+0x40>
            buf[i++] = digits[num % base];
    8000081e:	40a805bb          	subw	a1,a6,a0
    80000822:	2585                	addw	a1,a1,1
    for (int j = 0; j < i / 2; j++) {
    80000824:	4015d81b          	sraw	a6,a1,0x1
    80000828:	fc0800e3          	beqz	a6,800007e8 <print_uint+0x2c>
    8000082c:	fff58713          	add	a4,a1,-1
    80000830:	972a                	add	a4,a4,a0
    80000832:	982a                	add	a6,a6,a0
        buf[j] = buf[i - j - 1];
    80000834:	00074603          	lbu	a2,0(a4)
        char temp = buf[j];
    80000838:	0007c683          	lbu	a3,0(a5)
    for (int j = 0; j < i / 2; j++) {
    8000083c:	0785                	add	a5,a5,1
    8000083e:	177d                	add	a4,a4,-1
        buf[j] = buf[i - j - 1];
    80000840:	fec78fa3          	sb	a2,-1(a5)
        buf[i - j - 1] = temp;
    80000844:	00d700a3          	sb	a3,1(a4)
    for (int j = 0; j < i / 2; j++) {
    80000848:	ff0796e3          	bne	a5,a6,80000834 <print_uint+0x78>
    console_write(buf, len);
    8000084c:	ae9ff0ef          	jal	80000334 <console_write>
}
    80000850:	70a2                	ld	ra,40(sp)
    80000852:	7402                	ld	s0,32(sp)
    80000854:	6145                	add	sp,sp,48
    80000856:	8082                	ret

0000000080000858 <print_pointer>:

void print_pointer(uintptr_t ptr) {
    80000858:	1101                	add	sp,sp,-32
    8000085a:	e822                	sd	s0,16(sp)
    8000085c:	e426                	sd	s1,8(sp)
    8000085e:	ec06                	sd	ra,24(sp)
    80000860:	1000                	add	s0,sp,32
    80000862:	84aa                	mv	s1,a0
    console_puts("0x");
    80000864:	00001517          	auipc	a0,0x1
    80000868:	a9c50513          	add	a0,a0,-1380 # 80001300 <_etext+0x300>
    8000086c:	abdff0ef          	jal	80000328 <console_puts>
    print_uint(ptr, 16, 0);
}
    80000870:	6442                	ld	s0,16(sp)
    80000872:	60e2                	ld	ra,24(sp)
    print_uint(ptr, 16, 0);
    80000874:	8526                	mv	a0,s1
}
    80000876:	64a2                	ld	s1,8(sp)
    print_uint(ptr, 16, 0);
    80000878:	4601                	li	a2,0
    8000087a:	45c1                	li	a1,16
}
    8000087c:	6105                	add	sp,sp,32
    print_uint(ptr, 16, 0);
    8000087e:	bf3d                	j	800007bc <print_uint>
	...
