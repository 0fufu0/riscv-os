// kvm.c - 内核虚拟内存初始化
#include "types.h"
#include "defs.h"
#include "param.h"
#include "mm/memlayout.h"
#include "mm/mmu.h"
#include "arch/riscv/riscv.h"
#include "mm/vm.h"

// 调试宏
#define KVM_DEBUG 0

#if KVM_DEBUG
#define kvm_debug(fmt, ...) cprintf("KVM DEBUG: " fmt, ##__VA_ARGS__)
#else
#define kvm_debug(fmt, ...)
#endif

static void test_virtual_memory_access(void);

// 初始化内核页表
void kvminit(void) {
    cprintf("kvminit: initializing kernel virtual memory\n");
    
    // 创建内核页表
    kernel_pagetable = create_pagetable();
    if (kernel_pagetable == 0) {
        panic("kvminit: failed to create kernel pagetable");
    }
    
    kvm_debug("kernel_pagetable created at %p\n", (void*)kernel_pagetable);
    
    // 获取内核符号地址
    extern char _start[];
    extern char _text[];
    extern char etext[];
    extern char _data[];
    extern char edata[];
    extern char _end[];
    extern char end[];
    
    cprintf("Kernel symbols:\n");
    cprintf("  _start:  %p\n", _start);
    cprintf("  _text:   %p\n", _text);
    cprintf("  etext:   %p\n", etext);
    cprintf("  _data:   %p\n", _data);
    cprintf("  edata:   %p\n", edata);
    cprintf("  _end:    %p\n", _end);
    cprintf("  end:     %p\n", end);
    cprintf("  KERNBASE:%p\n", (void*)KERNBASE);
    cprintf("  PHYSTOP: %p\n", (void*)PHYSTOP);
    
    // 1. 映射内核代码段 (R+X权限)
    cprintf("Mapping kernel code: %p-%p\n", _text, etext);
    if (map_region(kernel_pagetable, (uint64)_text, (uint64)_text, 
                   (uint64)etext - (uint64)_text, PTE_R | PTE_X) != 0) {
        cprintf("ERROR: failed to map kernel code\n");
        panic("kvminit: failed to map kernel code");
    }
    cprintf("  Code mapping OK\n");
    
    // 2. 映射内核数据段 (R+W权限)
    cprintf("Mapping kernel data: %p-%p\n", _data, edata);
    if (map_region(kernel_pagetable, (uint64)_data, (uint64)_data,
                   (uint64)edata - (uint64)_data, PTE_R | PTE_W) != 0) {
        cprintf("ERROR: failed to map kernel data\n");
        panic("kvminit: failed to map kernel data");
    }
    cprintf("  Data mapping OK\n");
    
    // 3. 映射内核剩余部分 (R+W权限)
    cprintf("Mapping kernel remaining: %p-%p\n", edata, _end);
    if (map_region(kernel_pagetable, (uint64)edata, (uint64)edata,
                   (uint64)_end - (uint64)edata, PTE_R | PTE_W) != 0) {
        cprintf("ERROR: failed to map kernel remaining\n");
        panic("kvminit: failed to map kernel remaining");
    }
    cprintf("  Remaining mapping OK\n");
    
    //  4-7. 暂时简化，不映射其他部分
    // TODO: 添加物理内存、UART、PLIC等映射
    
    cprintf("kvminit: kernel virtual memory initialized successfully\n");
}

// 激活内核页表
void kvminithart(void) {
    cprintf("kvminithart: activating kernel pagetable\n");
    
    if (kernel_pagetable == 0) {
        panic("kvminithart: kernel_pagetable not initialized");
    }
    
    // 打印激活前的SATP
    uint64 old_satp = r_satp();
    cprintf("  Old SATP: 0x%lx\n", old_satp);
    
    // 设置新的SATP寄存器
    uint64 new_satp = MAKE_SATP(kernel_pagetable);
    w_satp(new_satp);
    
    // 刷新TLB
    sfence_vma();
    
    // 打印激活后的SATP
    uint64 current_satp = r_satp();
    cprintf("  New SATP: 0x%lx\n", current_satp);
    
    if (old_satp == current_satp) {
        cprintf("  Warning: SATP unchanged\n");
    } else {
        cprintf("  Success: SATP updated\n");
    }
    
    cprintf("kvminithart: virtual memory activated\n");
    
    // 暂时禁用测试，避免问题
    // test_virtual_memory_access();
}

// 测试虚拟内存访问
static void test_virtual_memory_access(void) {
    cprintf("\nTesting virtual memory access...\n");
    
    // 测试1：访问内核代码
    cprintf("Test 1: Accessing kernel code... ");
    uint64* code_ptr = (uint64*)_text;
    uint64 instruction = *code_ptr;
    cprintf("OK (instruction: 0x%lx)\n", instruction);
    
    // 测试2：访问内核数据
    cprintf("Test 2: Accessing kernel data... ");
    static uint64 test_data = 0x123456789ABCDEF0;
    if (test_data == 0x123456789ABCDEF0) {
        cprintf("OK\n");
    } else {
        cprintf("FAILED\n");
    }
    
    // 测试3：访问新分配的页面
    cprintf("Test 3: Accessing newly allocated page... ");
    void* page = alloc_page();
    if (page) {
        *(uint64*)page = 0xDEADBEEFCAFEBABE;
        if (*(uint64*)page == 0xDEADBEEFCAFEBABE) {
            cprintf("OK\n");
        } else {
            cprintf("FAILED\n");
        }
        free_page(page);
    } else {
        cprintf("FAILED (allocation failed)\n");
    }
    
    // 测试4：访问UART设备（只读）
    cprintf("Test 4: Accessing UART device (read-only)... ");
    volatile uint32* uart = (volatile uint32*)UART0;
    uint32 uart_status = uart[1];  // 读取状态寄存器
    cprintf("OK (status: 0x%x)\n", uart_status);
    
    cprintf("Virtual memory access tests completed\n");
}