// vm.h - 虚拟内存管理头文件
#ifndef _VM_H
#define _VM_H

#include "types.h"
#include "arch/riscv/riscv.h"

// 全局内核页表
extern pagetable_t kernel_pagetable;

// 页表管理函数
pagetable_t create_pagetable(void);
int map_page(pagetable_t pt, uint64 va, uint64 pa, int perm);
int unmap_page(pagetable_t pt, uint64 va);
pte_t* walk(pagetable_t pt, uint64 va, int create);
pte_t* walk_lookup(pagetable_t pt, uint64 va);
pte_t* walk_create(pagetable_t pt, uint64 va);
void destroy_pagetable(pagetable_t pt);
int map_region(pagetable_t pt, uint64 va, uint64 pa, uint64 size, int perm);
void dump_pagetable(pagetable_t pt, int level);
const char* pte_perm_str(pte_t pte);
pagetable_t copy_pagetable(pagetable_t src, uint64 size);  // 复制页表
int copy_page_range(pagetable_t dst, pagetable_t src, uint64 start, uint64 end);  // 复制页范围

// 内核虚拟内存函数
void kvminit(void);
void kvminithart(void);

// 测试函数
void test_virtual_memory(void);
void test_pagetable_basic(void);
void test_pagetable_advanced(void);
void test_virtual_memory_activation(void);
void test_virtual_memory_features(void);

#endif // _VM_H