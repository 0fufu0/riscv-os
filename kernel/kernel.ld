OUTPUT_ARCH("riscv")
ENTRY(_start)

SECTIONS {
    . = 0x80200000;  /* 在OpenSBI之后加载（0x80000000-0x80200000为OpenSBI空间） */
    .text : {
	*(.text.start)   /* 入口段 */
        _text = .;
        *(.text .text.*)
        . = ALIGN(0x1000);
        _etext = .;
        etext = .;
    }
    .rodata : {
        KEEP(*(.rodata .rodata.*))  /* 强制保留 */
    }
    .data : {
        _gp = . + 0x800;           /* 全局指针 */
        _data = .;
        *(.data .data.*)
        *(.sdata .sdata.*)         /* 小数据段 */
        edata = .;
    }
    .bss : {
        _bss_start = .;
        *(.bss .bss.*)
        _end = .;
        end = .;
    }
    . = ALIGN(0x1000); 
    stack_bottom = .;
    . += 4096;
    stack_top = .;
}