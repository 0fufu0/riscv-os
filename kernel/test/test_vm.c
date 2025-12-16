// test_vm.c - 页表和虚拟内存测试
#include "types.h"
#include "defs.h"
#include "param.h"
#include "mm/memlayout.h"
#include "mm/mmu.h"
#include "arch/riscv/riscv.h"
#include "mm/vm.h"
#include "lib/printf.h"

const char* pte_perm_str(uint64 pte) {
    static char str[10];
    str[0] = '\0';
    
    if (pte & PTE_V) strcat(str, "V");
    if (pte & PTE_R) strcat(str, "R");
    if (pte & PTE_W) strcat(str, "W");
    if (pte & PTE_X) strcat(str, "X");
    if (pte & PTE_U) strcat(str, "U");
    if (pte & PTE_G) strcat(str, "G");
    if (pte & PTE_A) strcat(str, "A");
    if (pte & PTE_D) strcat(str, "D");
    
    return str;
}

// 测试页表基本功能
void test_pagetable_basic(void) {
    cprintf("\n=== Testing Page Table Basic Functions ===\n");
    
    // 1. 创建页表
    cprintf("Test 1: Creating pagetable...\n");
    pagetable_t pt = create_pagetable();
    if (pt == 0) {
        cprintf("  FAILED: create_pagetable returned null\n");
        return;
    }
    cprintf("  SUCCESS: pagetable created at %p\n", (void*)pt);
    
    // 2. 映射页面
    cprintf("Test 2: Mapping pages...\n");
    uint64 va = 0x1000000;  // 虚拟地址: 16MB
    uint64 pa = (uint64)alloc_page();  // 分配物理页
    
    if (pa == 0) {
        cprintf("  FAILED: alloc_page failed\n");
        destroy_pagetable(pt);
        return;
    }
    
    cprintf("  Mapping VA=0x%p to PA=0x%p\n", (void*)va, (void*)pa);
    
    if (map_page(pt, va, pa, PTE_R | PTE_W) != 0) {
        cprintf("  FAILED: map_page failed\n");
        free_page((void*)pa);
        destroy_pagetable(pt);
        return;
    }
    cprintf("  SUCCESS: page mapped\n");
    
    // 3. 测试walk_lookup
    cprintf("Test 3: Looking up PTE...\n");
    pte_t* pte = walk_lookup(pt, va);
    if (pte == 0) {
        cprintf("  FAILED: walk_lookup returned null\n");
    } else if (!(*pte & PTE_V)) {
        cprintf("  FAILED: PTE not valid (0x%lx)\n", *pte);
    } else if (!(*pte & PTE_R) || !(*pte & PTE_W)) {
        cprintf("  FAILED: PTE permissions incorrect (0x%lx)\n", *pte);
    } else {
        uint64 mapped_pa = PTE2PA(*pte);
        if (mapped_pa == pa) {
            cprintf("  SUCCESS: PTE found, permissions correct, PA matches\n");
        } else {
            cprintf("  FAILED: PA mismatch (expected 0x%p, got 0x%p)\n", 
                   (void*)pa, (void*)mapped_pa);
        }
    }
    
    // 4. 测试数据访问
    cprintf("Test 4: Data access through mapping...\n");
    
    // 注意：这里我们还没有激活这个页表，所以不能直接通过虚拟地址访问
    // 但我们可以验证PTE设置正确
    cprintf("  PTE value: 0x%lx\n", *pte);
    cprintf("  PTE permissions: %s\n", pte_perm_str(*pte));
    
    // 5. 测试取消映射
    cprintf("Test 5: Unmapping page...\n");
    if (unmap_page(pt, va) != 0) {
        cprintf("  FAILED: unmap_page failed\n");
    } else {
        pte_t* pte_after = walk_lookup(pt, va);
        if (pte_after == 0 || !(*pte_after & PTE_V)) {
            cprintf("  SUCCESS: page unmapped\n");
        } else {
            cprintf("  FAILED: page still mapped (PTE=0x%lx)\n", *pte_after);
        }
    }
    
    // 6. 测试区域映射
    cprintf("Test 6: Region mapping...\n");
    uint64 region_va = 0x2000000;  // 32MB
    // 为简化，分别分配4个页面并映射
    void* pages[4];
    for (int i = 0; i < 4; i++) {
        pages[i] = alloc_page();
        if (pages[i] == 0) {
            cprintf("  FAILED: alloc_page failed for page %d\n", i);
            goto cleanup_region;
        }
        if (map_page(pt, region_va + i * PGSIZE, (uint64)pages[i], PTE_R | PTE_W) != 0) {
            cprintf("  FAILED: map_page failed for page %d\n", i);
            goto cleanup_region;
        }
    }
    
    cprintf("  SUCCESS: mapped 4 separate pages at VA=0x%p\n", (void*)region_va);
    
    // 验证所有页面都已映射
    for (int i = 0; i < 4; i++) {
        uint64 cur_va = region_va + i * PGSIZE;
        pte = walk_lookup(pt, cur_va);
        if (pte == 0 || !(*pte & PTE_V)) {
            cprintf("    Page %d at VA=0x%p not mapped\n", i, (void*)cur_va);
        }
    }
    cprintf("    All 4 pages correctly mapped\n");
cleanup_region:
    printf("Test printf: %d, %lx, %s\n", 123, 0x123456789abcdef0, "test");
    // 7. 测试页表打印
    cprintf("Test 7: Dumping pagetable...\n");
    dump_pagetable(pt, 2);
    
    // 8. 清理
    cprintf("Test 8: Cleaning up...\n");
    if (pa) free_page((void*)pa);
    // 释放4个单独分配的页面
    for (int i = 0; i < 4; i++) {
        if (pages[i]) free_page(pages[i]);
    }
    destroy_pagetable(pt);
    cprintf("  SUCCESS: resources freed\n");
    
    cprintf("=== Page Table Basic Tests Complete ===\n");
}

// 测试页表高级功能
void test_pagetable_advanced(void) {
    cprintf("\n=== Testing Page Table Advanced Functions ===\n");
    
    // 1. 测试多级页表创建
    cprintf("Test 1: Multi-level page table creation...\n");
    pagetable_t pt = create_pagetable();
    
    // 映射一个地址，这会创建多级页表
    uint64 va = 0x40000000;  // 1GB处
    uint64 pa = (uint64)alloc_page();
    
    if (map_page(pt, va, pa, PTE_R | PTE_W) == 0) {
        cprintf("  SUCCESS: Created multi-level page table for VA=0x%p\n", 
               (void*)va);
        
        // 验证各级VPN
        cprintf("  VPN[2] = %lu, VPN[1] = %lu, VPN[0] = %lu\n",
               VPN2(va), VPN1(va), VPN0(va));
    } else {
        cprintf("  FAILED: Could not create multi-level page table\n");
    }
    
    // 2. 测试权限位
    cprintf("Test 2: Permission bits...\n");
    
    // 测试只读权限
    uint64 va_ro = 0x50000000;
    uint64 pa_ro = (uint64)alloc_page();
    if (map_page(pt, va_ro, pa_ro, PTE_R) == 0) {
        pte_t* pte_ro = walk_lookup(pt, va_ro);
        if (pte_ro && (*pte_ro & PTE_R) && !(*pte_ro & PTE_W) && !(*pte_ro & PTE_X)) {
            cprintf("  SUCCESS: Read-only permissions correctly set\n");
        } else {
            cprintf("  FAILED: Read-only permissions incorrect\n");
        }
    }
    
    // 测试只执行权限
    uint64 va_xo = 0x60000000;
    uint64 pa_xo = (uint64)alloc_page();
    if (map_page(pt, va_xo, pa_xo, PTE_X) == 0) {
        pte_t* pte_xo = walk_lookup(pt, va_xo);
        if (pte_xo && (*pte_xo & PTE_X) && !(*pte_xo & PTE_R) && !(*pte_xo & PTE_W)) {
            cprintf("  SUCCESS: Execute-only permissions correctly set\n");
        } else {
            cprintf("  FAILED: Execute-only permissions incorrect\n");
        }
    }
    
    // 3. 测试用户权限
    cprintf("Test 3: User permissions...\n");
    uint64 va_user = 0x70000000;
    uint64 pa_user = (uint64)alloc_page();
    if (map_page(pt, va_user, pa_user, PTE_R | PTE_W | PTE_U) == 0) {
        pte_t* pte_user = walk_lookup(pt, va_user);
        if (pte_user && (*pte_user & PTE_U)) {
            cprintf("  SUCCESS: User permissions correctly set\n");
        } else {
            cprintf("  FAILED: User permissions not set\n");
        }
    }
    
    // 4. 测试映射冲突
    cprintf("Test 4: Mapping conflicts...\n");
    uint64 va_conflict = 0x80000000;
    uint64 pa1 = (uint64)alloc_page();
    uint64 pa2 = (uint64)alloc_page();
    
    // 第一次映射应该成功
    if (map_page(pt, va_conflict, pa1, PTE_R | PTE_W) == 0) {
        cprintf("  First mapping succeeded\n");
        
        // 第二次映射应该失败（冲突）
        if (map_page(pt, va_conflict, pa2, PTE_R | PTE_W) == -2) {
            cprintf("  SUCCESS: Second mapping correctly rejected (conflict)\n");
        } else {
            cprintf("  FAILED: Second mapping should have been rejected\n");
        }
    }
    
    // 5. 测试无效地址
    cprintf("Test 5: Invalid addresses...\n");
    
    // 测试超过MAXVA的地址
    uint64 va_invalid = MAXVA + PGSIZE;
    uint64 pa_valid = (uint64)alloc_page();
    pte_t* pte_invalid = walk(pt, va_invalid, 0);
    if (pte_invalid == 0) {
        cprintf("  SUCCESS: Walk correctly rejected invalid VA (>= MAXVA)\n");
    } else {
        cprintf("  FAILED: Walk should have rejected invalid VA\n");
    }
    
    // 6. 清理
    cprintf("Test 6: Cleaning up...\n");
    if (pa) free_page((void*)pa);
    if (pa_ro) free_page((void*)pa_ro);
    if (pa_xo) free_page((void*)pa_xo);
    if (pa_user) free_page((void*)pa_user);
    if (pa1) free_page((void*)pa1);
    if (pa2) free_page((void*)pa2);
    if (pa_valid) free_page((void*)pa_valid);
    destroy_pagetable(pt);
    cprintf("  SUCCESS: Resources freed\n");
    
    cprintf("=== Page Table Advanced Tests Complete ===\n");
}

// 测试虚拟内存激活
void test_virtual_memory_activation(void) {
    cprintf("\n=== Testing Virtual Memory Activation ===\n");
    
    // 1. 保存当前SATP
    uint64 old_satp = r_satp();
    cprintf("1. Current SATP before activation: 0x%lx\n", old_satp);
    
    // 2. 初始化内核虚拟内存
    cprintf("2. Initializing kernel virtual memory...\n");
    kvminit();
    
    // 3. 激活虚拟内存
    cprintf("3. Activating virtual memory...\n");
    kvminithart();
    
    // 4. 验证SATP已更新
    uint64 new_satp = r_satp();
    cprintf("4. New SATP after activation: 0x%lx\n", new_satp);
    
    if (old_satp != new_satp) {
        cprintf("   SUCCESS: SATP register updated\n");
    } else {
        cprintf("   WARNING: SATP register unchanged\n");
    }
    
    // 5. 测试虚拟地址访问
    cprintf("5. Testing virtual address access...\n");
    
    // 测试内核代码访问
    extern char _start[];
    cprintf("   Accessing kernel entry point at %p... ", _start);
    
    // 尝试读取内核入口点（应该成功）
    volatile uint64* test_ptr = (volatile uint64*)_start;
    uint64 test_value = *test_ptr;
    cprintf("OK (read 0x%lx)\n", test_value);
    
    // 测试UART访问
    cprintf("   Accessing UART at %p... ", (void*)UART0);
    volatile uint32* uart = (volatile uint32*)UART0;
    uint32 uart_status = uart[1];
    cprintf("OK (status: 0x%x)\n", uart_status);
    
    // 6. 测试新映射
    cprintf("6. Testing new mappings...\n");
    
    // 创建一个用户页表并映射
    pagetable_t user_pt = create_pagetable();
    uint64 user_va = 0x4000;  // 用户空间地址
    uint64 user_pa = (uint64)alloc_page();
    
    if (user_pt && user_pa) {
        if (map_page(user_pt, user_va, user_pa, PTE_R | PTE_W | PTE_U) == 0) {
            cprintf("   SUCCESS: Created user page table with mapping\n");
            
            // 注意：我们不能直接切换到用户页表，因为内核需要自己的映射
            // 这里只是验证我们可以创建用户映射
        }
    }
    
    // 7. 清理
    if (user_pt) destroy_pagetable(user_pt);
    if (user_pa) free_page((void*)user_pa);
    
    cprintf("=== Virtual Memory Activation Tests Complete ===\n");
}

// 综合测试：验证虚拟内存特性
void test_virtual_memory_features(void) {
    cprintf("\n=== Testing Virtual Memory Features ===\n");
    
    // 1. 测试地址隔离
    cprintf("1. Testing address space isolation...\n");
    
    pagetable_t pt1 = create_pagetable();
    pagetable_t pt2 = create_pagetable();
    
    uint64 va_same = 0x100000;  // 两个页表中相同的虚拟地址
    uint64 pa1 = (uint64)alloc_page();
    uint64 pa2 = (uint64)alloc_page();
    
    // 在两个页表中映射相同的虚拟地址到不同的物理地址
    map_page(pt1, va_same, pa1, PTE_R | PTE_W);
    map_page(pt2, va_same, pa2, PTE_R | PTE_W);
    
    // 验证两个映射是独立的
    pte_t* pte1 = walk_lookup(pt1, va_same);
    pte_t* pte2 = walk_lookup(pt2, va_same);
    
    if (pte1 && pte2 && (PTE2PA(*pte1) != PTE2PA(*pte2))) {
        cprintf("   SUCCESS: Address spaces are isolated\n");
        cprintf("   PT1 maps VA 0x%p -> PA 0x%p\n", 
               (void*)va_same, (void*)PTE2PA(*pte1));
        cprintf("   PT2 maps VA 0x%p -> PA 0x%p\n", 
               (void*)va_same, (void*)PTE2PA(*pte2));
    } else {
        cprintf("   FAILED: Address spaces not properly isolated\n");
    }
    
    // 2. 测试内存保护
    cprintf("2. Testing memory protection...\n");
    
    uint64 va_protected = 0x200000;
    uint64 pa_protected = (uint64)alloc_page();
    
    // 映射为只读
    map_page(pt1, va_protected, pa_protected, PTE_R);
    
    pte_t* pte_protected = walk_lookup(pt1, va_protected);
    if (pte_protected && (*pte_protected & PTE_R) && !(*pte_protected & PTE_W)) {
        cprintf("   SUCCESS: Read-only protection correctly set\n");
    } else {
        cprintf("   FAILED: Read-only protection not set correctly\n");
    }
    
    // 3. 测试页表共享
    cprintf("3. Testing page table sharing...\n");
    
    // 在两个页表中映射到同一个物理页
    uint64 va_shared = 0x300000;
    uint64 pa_shared = (uint64)alloc_page();
    
    map_page(pt1, va_shared, pa_shared, PTE_R | PTE_W);
    map_page(pt2, va_shared, pa_shared, PTE_R | PTE_W);  // 相同物理地址
    
    pte_t* pte_shared1 = walk_lookup(pt1, va_shared);
    pte_t* pte_shared2 = walk_lookup(pt2, va_shared);
    
    if (pte_shared1 && pte_shared2 && (PTE2PA(*pte_shared1) == PTE2PA(*pte_shared2))) {
        cprintf("   SUCCESS: Page sharing works (same PA in different PTs)\n");
    } else {
        cprintf("   FAILED: Page sharing not working\n");
    }
    
    // 4. 测试大区域映射
    cprintf("4. Testing large region mapping...\n");
    
    uint64 region_va = 0x1000000;
    uint64 region_pa = (uint64)alloc_pages(16);  // 16个连续页面
    uint64 region_size = PGSIZE * 16;
    
    if (region_pa && map_region(pt1, region_va, region_pa, region_size, PTE_R | PTE_W) == 0) {
        cprintf("   SUCCESS: Mapped 16-page region (%lu bytes)\n", region_size);
        
        // 验证所有页面都映射了
        int all_mapped = 1;
        for (int i = 0; i < 16; i++) {
            uint64 cur_va = region_va + i * PGSIZE;
            pte_t* cur_pte = walk_lookup(pt1, cur_va);
            if (cur_pte == 0 || !(*cur_pte & PTE_V)) {
                all_mapped = 0;
                break;
            }
        }
        
        if (all_mapped) {
            cprintf("   All 16 pages correctly mapped\n");
        }
    }
    
    // 5. 清理
    cprintf("5. Cleaning up...\n");
    
    destroy_pagetable(pt1);
    destroy_pagetable(pt2);
    if (pa1) free_page((void*)pa1);
    if (pa2) free_page((void*)pa2);
    if (pa_protected) free_page((void*)pa_protected);
    if (pa_shared) free_page((void*)pa_shared);
    // 释放区域的所有16个页面
    if (region_pa) {
        for (int i = 0; i < 16; i++) {
            free_page((void*)(region_pa + i * PGSIZE));
        }
    }
    
    cprintf("   SUCCESS: All resources freed\n");
    cprintf("=== Virtual Memory Features Tests Complete ===\n");
}

// 主测试函数
void test_virtual_memory(void) {
    cprintf("\n========== VIRTUAL MEMORY TEST SUITE ==========\n");
    
    // 阶段1：页表基本功能
    test_pagetable_basic();
    
    // 阶段2：页表高级功能
    test_pagetable_advanced();
    
    // 阶段3：虚拟内存激活
    test_virtual_memory_activation();
    
    // 阶段4：虚拟内存特性
    test_virtual_memory_features();
    
    cprintf("\n========== ALL VIRTUAL MEMORY TESTS COMPLETE ==========\n");
}