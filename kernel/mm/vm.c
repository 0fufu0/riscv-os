// vm.c - 虚拟内存管理系统
#include "types.h"
#include "defs.h"
#include "param.h"
#include "mm/memlayout.h"
#include "mm/mmu.h"
#include "arch/riscv/riscv.h"

// 调试宏
#define VM_DEBUG 0

#if VM_DEBUG
#define vm_debug(fmt, ...) cprintf("VM DEBUG: " fmt, ##__VA_ARGS__)
#else
#define vm_debug(fmt, ...)
#endif

// 全局内核页表
pagetable_t kernel_pagetable = 0;

// ==================== 页表遍历函数 ====================

// walk函数：遍历页表，查找或创建PTE
// pt: 根页表
// va: 虚拟地址
// create: 0=仅查找，1=必要时创建中间页表
pte_t* walk(pagetable_t pt, uint64 va, int create) {
    if (va >= MAXVA) {
        vm_debug("walk: va %p >= MAXVA %p\n", (void*)va, (void*)MAXVA);
        return 0;
    }
    
    pagetable_t cur = pt;
    
    // 三级页表遍历
    for (int level = 2; level > 0; level--) {
        uint64 idx = VPN_MASK(va, level);
        pte_t* pte = &cur[idx];
        
        vm_debug("walk: level=%d, idx=%lu, pte=%p\n", 
                level, idx, (void*)pte);
        
        if (*pte & PTE_V) {
            // PTE有效，获取下一级页表
            cur = (pagetable_t)PTE2PA(*pte);
            vm_debug("walk: valid PTE, next level at %p\n", (void*)cur);
        } else {
            // PTE无效
            if (create) {
                // 需要创建新的页表
                pagetable_t new_table = (pagetable_t)alloc_page();
                if (new_table == 0) {
                    vm_debug("walk: failed to allocate page for level %d\n", level);
                    return 0;
                }
                
                // 清空新页表
                memset(new_table, 0, PGSIZE);
                
                // 设置PTE指向新页表
                *pte = PA2PTE((uint64)new_table) | PTE_V;
                cur = new_table;
                
                vm_debug("walk: created new page table at %p\n", (void*)cur);
            } else {
                // 不需要创建，返回0
                vm_debug("walk: PTE not valid and create=0\n");
                return 0;
            }
        }
    }
    
    // 最后一级
    uint64 idx = VPN_MASK(va, 0);
    pte_t* pte = &cur[idx];
    
    vm_debug("walk: final PTE at %p (idx=%lu)\n", (void*)pte, idx);
    return pte;
}

// 仅查找，不创建
pte_t* walk_lookup(pagetable_t pt, uint64 va) {
    return walk(pt, va, 0);
}

// 查找并创建（如果需要）
pte_t* walk_create(pagetable_t pt, uint64 va) {
    return walk(pt, va, 1);
}

// ==================== 页表操作函数 ====================

// 创建新的空页表
pagetable_t create_pagetable(void) {
    pagetable_t pt = (pagetable_t)alloc_page();
    if (pt == 0) {
        cprintf("create_pagetable: failed to allocate page\n");
        return 0;
    }
    
    // 清空页表
    memset(pt, 0, PGSIZE);
    
    vm_debug("create_pagetable: created at %p\n", (void*)pt);
    return pt;
}

// 映射单个页面
int map_page(pagetable_t pt, uint64 va, uint64 pa, int perm) {
    if (pt == 0) {
        cprintf("map_page: null pagetable\n");
        return -1;
    }
    
    // 检查地址对齐
    if ((va & PGMASK) != 0 || (pa & PGMASK) != 0) {
        cprintf("map_page: unaligned address va=%p pa=%p\n", 
                (void*)va, (void*)pa);
        return -1;
    }
    
    vm_debug("map_page: mapping va=%p -> pa=%p perm=0x%x\n", 
            (void*)va, (void*)pa, perm);
    
    // 获取或创建PTE
    pte_t* pte = walk_create(pt, va);
    if (pte == 0) {
        cprintf("map_page: walk_create failed for va=%p\n", (void*)va);
        return -1;
    }
    
    // 检查是否已经映射
    if (*pte & PTE_V) {
        uint64 old_pa = PTE2PA(*pte);
        int old_perm = *pte & PTE_FLAGS_MASK; // 假设PTE_PERM_MASK是权限位掩码
        if (old_pa == pa && old_perm == perm) {
            vm_debug("map_page: va=%p already mapped with same pa/perms, skipping\n", (void*)va);
            return 0; // 相同映射，允许
        }
        cprintf("map_page: va=%p already mapped\n", (void*)va);
        return -2;
    }
    
    // 设置PTE
    *pte = PA2PTE(pa) | perm | PTE_V;
    
    vm_debug("map_page: PTE set to 0x%lx\n", *pte);
    return 0;
}

// 取消映射单个页面
int unmap_page(pagetable_t pt, uint64 va) {
    pte_t* pte = walk_lookup(pt, va);
    if (pte == 0 || !(*pte & PTE_V)) {
        return -1;  // 未映射
    }
    
    *pte = 0;
    return 0;
}

// 映射一段内存区域
int map_region(pagetable_t pt, uint64 va, uint64 pa, uint64 size, int perm) {
    if (size == 0) {
        return 0;
    }
    
    vm_debug("map_region: mapping region va=%p pa=%p size=%lu perm=0x%x\n",
            (void*)va, (void*)pa, size, perm);
    
    // 对齐到页边界
    uint64 va_start = PGROUNDDOWN(va);
    uint64 pa_start = PGROUNDDOWN(pa);
    uint64 va_end = PGROUNDDOWN(va + size - 1);
    
    uint64 num_pages = (va_end - va_start) / PGSIZE + 1;
    
    vm_debug("map_region: %lu pages from va=%p to va=%p\n",
            num_pages, (void*)va_start, (void*)va_end);
    
    int skipped = 0;
    for (uint64 i = 0; i < num_pages; i++) {
        uint64 cur_va = va_start + i * PGSIZE;
        uint64 cur_pa = pa_start + i * PGSIZE;
        
        // 检查是否已经映射
        pte_t* pte = walk_lookup(pt, cur_va);
        if (pte && (*pte & PTE_V)) {
            vm_debug("map_region: page at va=%p already mapped, skipping\n", 
                    (void*)cur_va);
            skipped++;
            continue;
        }
        
        int ret = map_page(pt, cur_va, cur_pa, perm);
        if (ret != 0) {
            cprintf("map_region: failed at page %lu (va=%p)\n", i, (void*)cur_va);
            
            // 清理已建立的映射
            for (uint64 j = 0; j < i; j++) {
                unmap_page(pt, va_start + j * PGSIZE);
            }
            return ret;
        }
    }
    
    vm_debug("map_region: successfully mapped %lu pages (skipped %d)\n", 
            num_pages - skipped, skipped);
    return 0;
}
/*int map_region(pagetable_t pt, uint64 va, uint64 pa, uint64 size, int perm) {
    if (size == 0) {
        return 0;
    }
    
    vm_debug("map_region: mapping region va=%p pa=%p size=%lu perm=0x%x\n",
            (void*)va, (void*)pa, size, perm);
    
    // 对齐到页边界
    uint64 va_start = PGROUNDDOWN(va);
    uint64 pa_start = PGROUNDDOWN(pa);
    uint64 va_end = PGROUNDDOWN(va + size - 1);
    
    uint64 num_pages = (va_end - va_start) / PGSIZE + 1;
    
    vm_debug("map_region: %lu pages from va=%p to va=%p\n",
            num_pages, (void*)va_start, (void*)va_end);
    
    for (uint64 i = 0; i < num_pages; i++) {
        uint64 cur_va = va_start + i * PGSIZE;
        uint64 cur_pa = pa_start + i * PGSIZE;
        
        int ret = map_page(pt, cur_va, cur_pa, perm);
        if (ret != 0) {
            cprintf("map_region: failed at page %lu (va=%p)\n", i, (void*)cur_va);
            
            // 清理已建立的映射
            for (uint64 j = 0; j < i; j++) {
                unmap_page(pt, va_start + j * PGSIZE);
            }
            return ret;
        }
    }
    
    vm_debug("map_region: successfully mapped %lu pages\n", num_pages);
    return 0;
}*/

// ==================== 页表销毁函数 ====================

// 递归释放页表
static void free_pagetable_recursive(pagetable_t pt, int level) {
    if (pt == 0) {
        return;
    }
    
    vm_debug("free_pagetable_recursive: level=%d, pt=%p\n", level, (void*)pt);
    
    for (int i = 0; i < PTE_PER_PAGE; i++) {
        pte_t pte = pt[i];
        if (pte & PTE_V) {
            // 如果是中间页表（不是叶子页表）
            if (level > 0 && !(pte & (PTE_R | PTE_W | PTE_X))) {
                // 递归释放下级页表
                free_pagetable_recursive((pagetable_t)PTE2PA(pte), level - 1);
            }
            // 清空PTE
            pt[i] = 0;
        }
    }
    
    // 释放页表本身
    free_page(pt);
}

// 销毁整个页表
void destroy_pagetable(pagetable_t pt) {
    if (pt == 0) {
        return;
    }
    
    vm_debug("destroy_pagetable: destroying pagetable at %p\n", (void*)pt);
    free_pagetable_recursive(pt, 2);
}

// 用于测试的free_pagetable函数（兼容旧代码）
void free_pagetable(pagetable_t pt, int level) {
    if (pt == 0) {
        return;
    }
    
    vm_debug("free_pagetable: freeing pagetable at %p (level=%d)\n", 
            (void*)pt, level);
    free_pagetable_recursive(pt, level);
}

// ==================== 调试函数 ====================

// 权限位转字符串
static const char* pte_perm_str(pte_t pte) {
    static char buf[10];
    buf[0] = (pte & PTE_V) ? 'V' : '-';
    buf[1] = (pte & PTE_R) ? 'R' : '-';
    buf[2] = (pte & PTE_W) ? 'W' : '-';
    buf[3] = (pte & PTE_X) ? 'X' : '-';
    buf[4] = (pte & PTE_U) ? 'U' : '-';
    buf[5] = (pte & PTE_G) ? 'G' : '-';
    buf[6] = (pte & PTE_A) ? 'A' : '-';
    buf[7] = (pte & PTE_D) ? 'D' : '-';
    buf[8] = '\0';
    return buf;
}

// 递归打印页表
static void dump_pagetable_recursive(pagetable_t pt, int level, uint64 base_va) {
    if (pt == 0) {
        cprintf("NULL\n");
        return;
    }
    
    char prefix[32];
    for (int i = 0; i < level; i++) {
        prefix[i * 2] = ' ';
        prefix[i * 2 + 1] = ' ';
    }
    prefix[level * 2] = '\0';
    
    int entries_printed = 0;
    for (int i = 0; i < PTE_PER_PAGE; i++) {
        pte_t pte = pt[i];
        if (pte & PTE_V) {
            uint64 child_va = base_va | ((uint64)i << VPN_SHIFT(level));
            uint64 pa = PTE2PA(pte);
            
            cprintf("%s[%d] VA: 0x%lx -> PA: 0x%lx [%s]\n",
                   prefix, i, child_va, pa, pte_perm_str(pte));
            
            entries_printed++;
            
            // 如果是中间页表，递归打印
            if (level > 0 && !(pte & (PTE_R | PTE_W | PTE_X))) {
                dump_pagetable_recursive((pagetable_t)pa, level - 1, child_va);
            }
        }
    }
    
    if (entries_printed == 0) {
        cprintf("%s(empty)\n", prefix);
    }
}

// 打印页表内容
void dump_pagetable(pagetable_t pt, int level) {
    if (pt == 0) {
        cprintf("dump_pagetable: null pagetable\n");
        return;
    }
    
    cprintf("=== Page Table Dump (level %d) at %p ===\n", level, (void*)pt);
    dump_pagetable_recursive(pt, level, 0);
    cprintf("=== End of Page Table Dump ===\n");
}

// ==================== 页表复制函数 ====================

// 复制一页的内容
static int copy_page_content(pagetable_t dst, pagetable_t src, uint64 va) {
    pte_t *src_pte, *dst_pte;
    uint64 pa;
    void *mem;
    
    // 查找源PTE
    src_pte = walk_lookup(src, va);
    if(src_pte == 0 || !(*src_pte & PTE_V)) {
        return -1;  // 源页不存在
    }
    
    // 分配新物理页
    mem = alloc_page();
    if(mem == 0) {
        return -1;  // 内存不足
    }
    
    // 复制页内容
    memmove(mem, (void*)PTE2PA(*src_pte), PGSIZE);
    
    // 在目标页表中映射该页
    pa = (uint64)mem;
    int perm = *src_pte & PTE_FLAGS_MASK;
    if(map_page(dst, va, pa, perm) != 0) {
        free_page(mem);
        return -1;
    }
    
    return 0;
}

// 复制页范围
int copy_page_range(pagetable_t dst, pagetable_t src, uint64 start, uint64 end) {
    uint64 va;
    
    // 对齐到页边界
    start = PGROUNDDOWN(start);
    end = PGROUNDUP(end);
    
    for(va = start; va < end; va += PGSIZE) {
        pte_t *pte = walk_lookup(src, va);
        if(pte == 0 || !(*pte & PTE_V)) {
            continue;  // 该页未映射，跳过
        }
        
        if(copy_page_content(dst, src, va) != 0) {
            // 复制失败，清理已复制的页
            for(uint64 v = start; v < va; v += PGSIZE) {
                pte_t *p = walk_lookup(dst, v);
                if(p && (*p & PTE_V)) {
                    free_page((void*)PTE2PA(*p));
                    *p = 0;
                }
            }
            return -1;
        }
    }
    
    return 0;
}

// 复制整个页表
pagetable_t copy_pagetable(pagetable_t src, uint64 size) {
    pagetable_t dst;
    
    // 创建新页表
    dst = create_pagetable();
    if(dst == 0) {
        return 0;
    }
    
    // 复制所有页
    if(copy_page_range(dst, src, 0, size) != 0) {
        destroy_pagetable(dst);
        return 0;
    }
    
    return dst;
}