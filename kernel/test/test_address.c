// test_address.c - 测试地址计算
#include "types.h"
#include "defs.h"
#include "param.h"
#include "mm/memlayout.h"

// 测试地址计算
void test_address_calc(void) {
    cprintf("\n=== Address Calculation Test ===\n");
    
    // 获取end符号
    extern char end[];
    cprintf("1. end symbol address: 0x%p\n", end);
    
    // 计算起始地址
    uint64 start = PGROUNDUP((uint64)end);
    cprintf("2. PGROUNDUP(end): 0x%p\n", (void*)start);
    
    cprintf("3. KERNBASE: 0x%p\n", (void*)KERNBASE);
    cprintf("4. PHYSTOP: 0x%p\n", (void*)PHYSTOP);
    
    // 计算内存大小
    uint64 mem_size = PHYSTOP - start;
    uint64 total_pages = mem_size / PGSIZE;
    
    // 避免使用浮点数，用整数计算MB和KB
    uint64 mem_size_mb = mem_size / (1024 * 1024);
    uint64 mem_size_kb = (mem_size % (1024 * 1024)) / 1024;

    cprintf("5. Available memory: %lu bytes (%lu MB %lu KB)\n", 
           mem_size, mem_size_mb, mem_size_kb);
    cprintf("6. Available pages: %lu\n", total_pages);
    
    // 打印前几个页面的地址
    cprintf("\n7. First few page addresses:\n");
    for (int i = 0; i < 5; i++) {
        uint64 addr = start + i * PGSIZE;
        cprintf("   Page %d: 0x%p\n", i, (void*)addr);
    }
    
    cprintf("\n=== Address Test Complete ===\n");
}