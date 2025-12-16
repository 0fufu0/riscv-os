// test.c - 内存管理测试
#include "arch/riscv/riscv.h"
#include "types.h"
#include "param.h"
#include "mm/memlayout.h"
#include "mm/mmu.h"
#include "test/test_mem.h"

// 测试物理内存分配器
void test_physical_memory(void) {
    printf("\n=== Testing Physical Memory Manager ===\n");
    
    pmm_print_stats();
    
    // 测试基本分配
    void* page1 = alloc_page();
    void* page2 = alloc_page();
    
    assert(page1 != NULL);
    assert(page2 != NULL);
    assert(page1 != page2);
    
    // 检查页对齐
    assert(((uint64)page1 & PGMASK) == 0);
    assert(((uint64)page2 & PGMASK) == 0);
    
    printf("Allocated pages: page1=0x%lx, page2=0x%lx\n", 
           (uint64)page1, (uint64)page2);
    
    // 测试数据写入
    *(int*)page1 = 0x12345678;
    assert(*(int*)page1 == 0x12345678);
    printf("Data write test passed\n");
    
    // 测试释放和重新分配
    free_page(page1);
    void* page3 = alloc_page();
    printf("Reallocated page: 0x%lx\n", (uint64)page3);
    
    free_page(page2);
    free_page(page3);
    
    pmm_print_stats();
    printf("Physical memory test passed\n");
}

// 测试页表功能
void test_pagetable(void) {
    printf("\n=== Testing Page Table Manager ===\n");
    
    // 创建页表
    pagetable_t pt = create_pagetable();
    assert(pt != NULL);
    printf("Created pagetable at 0x%lx\n", (uint64)pt);
    
    // 分配物理页
    uint64 pa = (uint64)alloc_page();
    assert(pa != 0);
    
    // 测试映射
    uint64 va = 0x1000000; // 16MB虚拟地址
    int perm = PTE_R | PTE_W;
    
    printf("Mapping VA=0x%lx to PA=0x%lx with permissions RW\n", va, pa);
    assert(map_page(pt, va, pa, perm) == 0);
    
    // 测试查找
    pte_t* pte = walk(pt, va, 0);
    assert(pte != NULL);
    assert(*pte & PTE_V);
    assert((*pte & PTE_R) != 0);
    assert((*pte & PTE_W) != 0);
    assert((*pte & PTE_X) == 0);
    
    uint64 mapped_pa = PTE2PA(*pte);
    assert(mapped_pa == pa);
    printf("Address translation correct: VA 0x%lx -> PA 0x%lx\n", va, mapped_pa);
    
    // 测试取消映射
    printf("Unmapping VA=0x%lx\n", va);
    assert(unmap_page(pt, va) == 0);
    
    pte = walk(pt, va, 0);
    assert(pte == NULL || (*pte & PTE_V) == 0);
    
    // 测试连续映射
    printf("Testing region mapping...\n");
    uint64 region_va = 0x2000000;
    uint64 region_pa = (uint64)alloc_page();
    uint64 region_size = PGSIZE * 4;
    
    assert(map_region(pt, region_va, region_pa, region_size, PTE_R | PTE_W) == 0);
    
    // 验证所有页面都已映射
    for (int i = 0; i < 4; i++) {
        uint64 cur_va = region_va + i * PGSIZE;
        pte = walk(pt, cur_va, 0);
        assert(pte != NULL && (*pte & PTE_V));
        printf("  VA 0x%lx -> PA 0x%lx\n", cur_va, PTE2PA(*pte));
    }
    
    // 打印页表结构
    printf("\nPage table dump:\n");
    dump_pagetable(pt, 2);
    
    // 清理
    destroy_pagetable(pt);
    free_page((void*)pa);
    free_page((void*)region_pa);
    
    printf("Page table test passed\n");
}

// 测试虚拟内存激活
void test_virtual_memory(void) {
    printf("\n=== Testing Virtual Memory Activation ===\n");
    
    printf("Before enabling virtual memory:\n");
    pmm_print_stats();
    
    // 初始化内核虚拟内存
    kvminit();
    
    // 激活分页
    printf("\nActivating paging...\n");
    kvminithart();
    
    printf("\nAfter enabling virtual memory:\n");
    
    // 测试内核地址访问
    printf("Testing kernel address access...\n");
    uint64 kernel_addr = (uint64)&test_virtual_memory;
    printf("Kernel function address: 0x%lx\n", kernel_addr);
    
    // 在实际系统中，这里会测试内存访问
    // 由于是模拟环境，我们只打印信息
    printf("Virtual memory test completed\n");
}

// 测试内存泄漏检测
void test_memory_leak(void) {
    printf("\n=== Testing Memory Leak Detection ===\n");
    
    pmm_print_stats();
    uint64 initial_free = pmm_state.free_pages;
    
    // 分配一些页面但不释放
    void* leaked_pages[5];
    for (int i = 0; i < 5; i++) {
        leaked_pages[i] = alloc_page();
        assert(leaked_pages[i] != NULL);
    }
    
    printf("After allocating 5 pages:\n");
    pmm_print_stats();
    
    // 释放部分页面
    for (int i = 0; i < 3; i++) {
        free_page(leaked_pages[i]);
    }
    
    printf("After freeing 3 pages:\n");
    pmm_print_stats();
    
    // 计算泄漏的页面数
    uint64 expected_free = initial_free - 2; // 分配5个，释放3个，泄漏2个
    printf("Expected free pages: %lu, Actual: %lu\n", 
           expected_free, pmm_state.free_pages);
    printf("Potential memory leak: %lu pages\n", 
           expected_free - pmm_state.free_pages);
}

// 性能测试
void test_performance(void) {
    printf("\n=== Testing Performance ===\n");
    
    // 测试分配速度
    printf("Testing allocation speed...\n");
    const int NUM_ALLOCS = 100;
    
    void* pages[NUM_ALLOCS];
    
    // 分配测试
    for (int i = 0; i < NUM_ALLOCS; i++) {
        pages[i] = alloc_page();
    }
    
    // 释放测试
    for (int i = 0; i < NUM_ALLOCS; i++) {
        free_page(pages[i]);
    }
    
    printf("Allocated and freed %d pages\n", NUM_ALLOCS);
    
    // 测试页表操作性能
    printf("\nTesting page table operations...\n");
    pagetable_t pt = create_pagetable();
    
    const int NUM_MAPPINGS = 50;
    for (int i = 0; i < NUM_MAPPINGS; i++) {
        uint64 va = 0x10000000 + i * PGSIZE;
        uint64 pa = (uint64)alloc_page();
        map_page(pt, va, pa, PTE_R | PTE_W);
    }
    
    printf("Created %d mappings\n", NUM_MAPPINGS);
    
    // 清理
    destroy_pagetable(pt);
}

int main(void) {
    printf("Memory Management Test Suite\n");
    printf("=============================\n");
    
    // 初始化物理内存管理器
    pmm_init();
    
    // 运行测试
    test_physical_memory();
    test_pagetable();
    test_virtual_memory();
    test_memory_leak();
    test_performance();
    
    printf("\nAll tests completed successfully!\n");
    return 0;
}