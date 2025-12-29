/* 用户程序链接脚本 */

OUTPUT_ARCH(riscv)
ENTRY(_start)

SECTIONS
{
  /* 用户程序从虚拟地址0x0开始 */
  . = 0x0;

  .text : {
    *(.text .text.*)
  }

  . = ALIGN(0x1000);
  
  .rodata : {
    *(.rodata .rodata.*)
  }

  . = ALIGN(0x1000);

  .data : {
    *(.data .data.*)
  }

  .bss : {
    *(.bss .bss.*)
    *(COMMON)
  }

  /* 删除调试信息 */
  /DISCARD/ : {
    *(.comment)
  }
}
