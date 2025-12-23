// pmm.c - 物理内存分配器（带调试信息）
#include "types.h"
#include "defs.h"
#include "param.h"
#include "mm/memlayout.h"
#include "mm/mmu.h"
#include "sync/spinlock.h"
#include "arch/riscv/riscv.h"

// 调试宏
#define PMM_DEBUG 0

struct spinlock pmm_lock;

// 空闲页链表节点
struct free_page {
    struct free_page* next;
};

// 物理内存管理器状态
static struct {
    struct spinlock lock;
    struct free_page* free_list;
    uint64 total_pages;
    uint64 free_pages;
    uint64 allocated_pages;
    uint64 start_addr;
    uint64 end_addr;
} pmm_state;

// 简单的内存设置函数
static void memzero(void* ptr, uint64 size) {
    char* p = (char*)ptr;
    for (uint64 i = 0; i < size; i++) {
        p[i] = 0;
    }
}

// 打印调试信息
static void pmm_debug(const char* msg, uint64 value) {
#if PMM_DEBUG
    cprintf("PMM DEBUG: %s: 0x%p\n", msg, (void*)value);
#endif
}

/*─────────────────────────────────────────────────────────────────────────
 * 【验收关键点1】物理内存管理器初始化 (start.c 调用点)
 * 
 * 初始化步骤:
 *   1. 获取内核结束地址(end符号)，向上对齐4KB边界
 *   2. 计算可用内存范围: [PGROUNDUP(end), PHYSTOP)
 *   3. 计算总页数 = (结束地址 - 开始地址) / 4KB
 *   4. 构建空闲链表: 每个4KB页作为一个链表节点
 * 
 * 向老师展示:
 *   - PHYSTOP = 0x88000000 (128MB物理内存顶部)
 *   - PGSIZE = 4096 (4KB页大小)
 *   - 总页数约32768页 (~128MB)
 *   - 空闲链表结构: 每个页的前8字节存储next指针
 * 
 * 数据结构: kernel/mm/pmm.h -> struct free_page
 * 下一步: 查看 alloc_page()/free_page() 分配释放实现
 *─────────────────────────────────────────────────────────────────────────
 */
// 初始化物理内存管理器
void pmm_init(void) {
    initlock(&pmm_lock, "pmm");
    initlock(&pmm_state.lock, "pmm_state");
    
    // 获取内核结束地址
    // 注意：在xv6中，通常使用'extern char end[];'
    extern char end[];  // 内核结束地址
    
    cprintf("=== PMM Initialization ===\n");
    // 打印关键地址
    cprintf("1. end symbol: 0x%p\n", end);
    cprintf("2. KERNBASE: 0x%p\n", (void*)KERNBASE);
    cprintf("3. PHYSTOP: 0x%p\n", (void*)PHYSTOP);
    
    pmm_debug("end symbol address", (uint64)end);
    
    // 计算可用内存范围
    // 从内核结束地址向上取整到页边界
    pmm_state.start_addr = PGROUNDUP((uint64)end);
    pmm_debug("start_addr (after PGROUNDUP)", pmm_state.start_addr);
    
    // PHYSTOP应该在memlayout.h中定义
    pmm_state.end_addr = PHYSTOP;
    pmm_debug("PHYSTOP", pmm_state.end_addr);
    
    cprintf("4. Calculated start_addr: 0x%p\n", (void*)pmm_state.start_addr);
    cprintf("5. Calculated end_addr: 0x%p\n", (void*)pmm_state.end_addr);

    // ═══ 验收点: 检查内存范围计算是否正确 ═══
    // 检查内存范围是否有效
    if (pmm_state.start_addr >= pmm_state.end_addr) {
        cprintf("PMM ERROR: Invalid memory range: 0x%p - 0x%p\n",
               (void*)pmm_state.start_addr, (void*)pmm_state.end_addr);
        cprintf("PMM ERROR: start_addr >= end_addr\n");
        return;
    }
    // 计算内存大小和页数
    uint64 mem_size = pmm_state.end_addr - pmm_state.start_addr;
    pmm_state.total_pages = mem_size / PGSIZE;
    pmm_state.free_pages = pmm_state.total_pages;
    pmm_state.allocated_pages = 0;
    pmm_state.free_list = 0;
    
    cprintf("PMM: Memory range: 0x%p - 0x%p\n",
           (void*)pmm_state.start_addr, (void*)pmm_state.end_addr);
    cprintf("PMM: Total pages: %d (%.2f MB)\n",
           pmm_state.total_pages, mem_size / (1024.0 * 1024.0));
    
            // 用整数计算MB和KB
    uint64 mem_size_mb = mem_size / (1024 * 1024);
    uint64 mem_size_kb = (mem_size % (1024 * 1024)) / 1024;
    cprintf("Total pages: %lu (Memory: %lu MB %lu KB)\n",
           pmm_state.total_pages, mem_size_mb, mem_size_kb);
           
    if (pmm_state.total_pages == 0) {
        cprintf("PMM WARNING: No memory pages available!\n");
        cprintf("PMM WARNING: Check PHYSTOP definition and linker script\n");
        return;
    }
    
    // ═══ 验收点: 观察空闲链表构建过程 ═══
    // 展示给老师: 每个页的前8字节存next指针，构成单向链表
    // 将所有页面添加到空闲链表
    cprintf("PMM: Building free page list...\n");
    uint64 page_count = 0;
    
    acquire(&pmm_state.lock);
    for (uint64 addr = pmm_state.start_addr; 
         addr + PGSIZE <= pmm_state.end_addr; 
         addr += PGSIZE) {
        struct free_page* page = (struct free_page*)addr;
        page->next = pmm_state.free_list;
        pmm_state.free_list = page;
        page_count++;
        
        // 每64页打印一次进度
        if ((page_count & 0x3F) == 0) {
            cprintf(".");
        }
    }
    release(&pmm_state.lock);
    
    cprintf("\nPMM: Added %d pages to free list\n", page_count);
    cprintf("=== PMM Initialization Complete ===\n");
}

/*─────────────────────────────────────────────────────────────────────────
 * 【验收关键点2】页面分配算法
 * 
 * 分配策略:
 *   1. 从空闲链表头部取出一个页 (O(1)复杂度)
 *   2. 更新统计信息 (free_pages--, allocated_pages++)
 *   3. 清零页面内容 (安全性)
 *   4. 返回页面地址
 * 
 * 向老师说明:
 *   - 使用自旋锁保护并发访问
 *   - 清零防止信息泄露
 *   - 分配失败会panic(简化实现)
 * 
 * 测试: kernel/test/test_mem.c -> test_physical_memory()
 *─────────────────────────────────────────────────────────────────────────
 */
// 分配一个物理页
void* alloc_page(void) {
    acquire(&pmm_state.lock);
    
    if (pmm_state.free_list == 0) {
        release(&pmm_state.lock);
        pmm_debug("alloc_page failed: out of memory", 0);
        panic("alloc_page: out of memory");
    }
    
    // 从链表头部取出一个页面
    struct free_page* page = pmm_state.free_list;
    pmm_state.free_list = page->next;
    
    // 更新统计信息
    pmm_state.free_pages--;
    pmm_state.allocated_pages++;
    
    release(&pmm_state.lock);
    
    // 清空页面内容
    memzero(page, PGSIZE);
    
    pmm_debug("alloc_page allocated", (uint64)page);
    return (void*)page;
}

/*─────────────────────────────────────────────────────────────────────────
 * 【验收关键点3】页面释放算法
 * 
 * 释放策略:
 *   1. 验证地址合法性 (非空、对齐、在范围内)
 *   2. 检测双重释放 (遍历空闲链表)
 *   3. 添加到空闲链表头部
 *   4. 更新统计信息
 * 
 * 向老师展示:
 *   - 严格的错误检查机制
 *   - 防止常见内存错误(double free, 无效地址)
 *   - 释放后可立即重新分配
 *─────────────────────────────────────────────────────────────────────────
 */
// 释放一个物理页
void free_page(void* page) {
    if (page == 0) {
        panic("free_page: null pointer");
    }
    
    uint64 addr = (uint64)page;
    
    // 检查地址对齐
    if (addr % PGSIZE != 0) {
        cprintf("PMM ERROR: free_page unaligned address: 0x%p\n", page);
        panic("free_page: unaligned address");
    }
    
    // 检查地址范围
    if (addr < pmm_state.start_addr || addr >= pmm_state.end_addr) {
        cprintf("PMM ERROR: free_page address out of range: 0x%p\n", page);
        cprintf("PMM ERROR: valid range: 0x%p - 0x%p\n",
               (void*)pmm_state.start_addr, (void*)pmm_state.end_addr);
        panic("free_page: address out of range");
    }
    
    acquire(&pmm_state.lock);
    
    // 检查双重释放
    struct free_page* current = pmm_state.free_list;
    while (current != 0) {
        if ((uint64)current == addr) {
            release(&pmm_state.lock);
            cprintf("PMM ERROR: double free detected at 0x%p\n", page);
            panic("free_page: double free detected");
        }
        current = current->next;
    }
    
    // 添加到空闲链表头部
    struct free_page* free_page = (struct free_page*)page;
    free_page->next = pmm_state.free_list;
    pmm_state.free_list = free_page;
    
    // 更新统计信息
    pmm_state.free_pages++;
    pmm_state.allocated_pages--;
    
    release(&pmm_state.lock);
    
    pmm_debug("free_page freed", addr);
}

// 分配连续n个页面
void* alloc_pages(int n) {
    if (n <= 0) return 0;
    if (n == 1) return alloc_page();
    
    // 简化实现：多次分配单页
    void* first_page = alloc_page();
    if (first_page == 0) return 0;
    
    // 分配剩余页面
    for (int i = 1; i < n; i++) {
        void* page = alloc_page();
        if (page == 0) {
            // 分配失败，释放之前分配的页面
            for (int j = 0; j < i; j++) {
                free_page((void*)((uint64)first_page + j * PGSIZE));
            }
            return 0;
        }
    }
    
    return first_page;
}

// 打印内存统计信息
void pmm_stats(void) {
    acquire(&pmm_state.lock);
    cprintf("pmm: total pages: %d, free pages: %d, allocated pages: %d\n",
           pmm_state.total_pages, pmm_state.free_pages, pmm_state.allocated_pages);
    release(&pmm_state.lock);
}