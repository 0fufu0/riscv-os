#ifndef _RISCV_H_
#define _RISCV_H_

#include "types.h"
#include "param.h"

// ==================== 页大小定义 ====================
#define PAGE_SHIFT 12
#define PGMASK (PGSIZE - 1)

// ==================== Sv39虚拟地址布局 ====================
// 39位虚拟地址分解：
// 38-30: VPN[2] (9位)
// 29-21: VPN[1] (9位)
// 20-12: VPN[0] (9位)
// 11-0:  offset (12位)
#define VA_BITS 39
#define VPN_BITS 9
#define OFFSET_BITS 12
#define LEVELS 3  // 三级页表


// VPN提取宏
#define VPN2(va) (((va) >> (2 * VPN_BITS + OFFSET_BITS)) & ((1 << VPN_BITS) - 1))
#define VPN1(va) (((va) >> (VPN_BITS + OFFSET_BITS)) & ((1 << VPN_BITS) - 1))
#define VPN0(va) (((va) >> OFFSET_BITS) & ((1 << VPN_BITS) - 1))
#define OFFSET(va) ((va) & ((1 << OFFSET_BITS) - 1))

// 通用VPN提取宏
#define VPN_SHIFT(level) (OFFSET_BITS + (2 - (level)) * VPN_BITS)
#define VPN_MASK(va, level) (((va) >> VPN_SHIFT(level)) & ((1 << VPN_BITS) - 1))


// 页表项（PTE）的标志位
#define PTE_V (1L << 0) // 有效位[citation:10]
#define PTE_R (1L << 1) // 可读[citation:10]
#define PTE_W (1L << 2) // 可写[citation:10]
#define PTE_X (1L << 3) // 可执行[citation:10]
#define PTE_U (1L << 4) // 用户模式可访问[citation:10]
#define PTE_G (1L << 5)  // 全局映射
#define PTE_A (1L << 6)  // 访问位
#define PTE_D (1L << 7)  // 脏位

// 权限组合
#define PTE_RW (PTE_R | PTE_W)
#define PTE_RX (PTE_R | PTE_X)
#define PTE_RWX (PTE_R | PTE_W | PTE_X)
#define PTE_USER_RW (PTE_R | PTE_W | PTE_U)
#define PTE_USER_RX (PTE_R | PTE_X | PTE_U)

// 页表项中物理页号(PPN)的移位和掩码（Sv39方案）
#define PTE_PPN_SHIFT 10
#define PTE_FLAGS_MASK 0x3FF  // 低10位是标志位
#define PTE_ADDR_MASK (~(uint64)PTE_FLAGS_MASK)
#define PTE_PPN_MASK ((1L << 44) - 1) // 假设PPN为44位

// 从PTE中提取物理地址(PA)
#define PTE2PA(pte) (((pte) >> PTE_PPN_SHIFT) << PAGE_SHIFT)
// 从物理地址(PA)生成PTE
#define PA2PTE(pa) (((pa) >> PAGE_SHIFT) << PTE_PPN_SHIFT)

// 每个页表的条目数 (4KB/8B = 512)
#define PTE_PER_PAGE 512

// ==================== SATP寄存器格式 ====================
// 控制状态寄存器（CSR）地址
#define SATP_SV39 (8L << 60) // Satp mode for Sv39[citation:10]
// 构造SATP寄存器值：MODE | ASID | PPN
#define MAKE_SATP(pagetable) (SATP_SV39 | (((uint64)(pagetable) >> PAGE_SHIFT)))


// ==================== 地址操作宏 ====================
#define PGROUNDUP(sz)  (((sz) + PGSIZE - 1) & ~PGMASK)
#define PGROUNDDOWN(a) (((a)) & ~PGMASK)

// ==================== 类型定义 ====================
typedef uint64 pte_t;
typedef pte_t* pagetable_t;

// ==================== 函数声明 ====================
// 物理内存管理
void pmm_init(void);
void* alloc_page(void);
void free_page(void* page);
void* alloc_pages(int n);
void pmm_stats(void);

// 页表管理
pagetable_t create_pagetable(void);
int map_page(pagetable_t pt, uint64 va, uint64 pa, int perm);
int unmap_page(pagetable_t pt, uint64 va);
pte_t* walk(pagetable_t pt, uint64 va, int create);
pte_t* walk_lookup(pagetable_t pt, uint64 va);
pte_t* walk_create(pagetable_t pt, uint64 va);
void destroy_pagetable(pagetable_t pt);
int map_region(pagetable_t pt, uint64 va, uint64 pa, uint64 size, int perm);
void dump_pagetable(pagetable_t pt, int level);

// 虚拟内存激活
void kvminit(void);
void kvminithart(void);

// ==================== 汇编指令封装 ====================
// 寄存器读写辅助函数（内联汇编）
static inline uint64
r_satp()
{
    uint64 x;
    asm volatile("csrr %0, satp" : "=r"(x));
    return x;
}

static inline void
w_satp(uint64 x)
{
    asm volatile("csrw satp, %0" :: "r"(x));
}

// TLB屏障指令，用于刷新TLB[citation:10]
static inline void
sfence_vma()
{
    asm volatile("sfence.vma zero, zero");
}

static inline uint64 
r_tp(void) {
    uint64 x;
    asm volatile("mv %0, tp" : "=r"(x));
    return x;
}

static inline void
w_tp(uint64 x) {
    asm volatile("mv tp, %0" :: "r"(x));
}

// ==================== 中断相关CSR寄存器 ====================

// sstatus - Supervisor Status Register
static inline uint64
r_sstatus()
{
    uint64 x;
    asm volatile("csrr %0, sstatus" : "=r"(x));
    return x;
}

static inline void
w_sstatus(uint64 x)
{
    asm volatile("csrw sstatus, %0" :: "r"(x));
}

// sstatus寄存器位定义
#define SSTATUS_SPP (1L << 8)  // Previous mode, 1=Supervisor, 0=User
#define SSTATUS_SPIE (1L << 5) // Supervisor Previous Interrupt Enable
#define SSTATUS_UPIE (1L << 4) // User Previous Interrupt Enable
#define SSTATUS_SIE (1L << 1)  // Supervisor Interrupt Enable
#define SSTATUS_UIE (1L << 0)  // User Interrupt Enable

// sie - Supervisor Interrupt Enable
static inline uint64
r_sie()
{
    uint64 x;
    asm volatile("csrr %0, sie" : "=r"(x));
    return x;
}

static inline void
w_sie(uint64 x)
{
    asm volatile("csrw sie, %0" :: "r"(x));
}

// sie寄存器位定义
#define SIE_SEIE (1L << 9) // external
#define SIE_STIE (1L << 5) // timer
#define SIE_SSIE (1L << 1) // software

// sip - Supervisor Interrupt Pending
static inline uint64
r_sip()
{
    uint64 x;
    asm volatile("csrr %0, sip" : "=r"(x));
    return x;
}

static inline void
w_sip(uint64 x)
{
    asm volatile("csrw sip, %0" :: "r"(x));
}

// stvec - Supervisor Trap Vector Base Address
static inline uint64
r_stvec()
{
    uint64 x;
    asm volatile("csrr %0, stvec" : "=r"(x));
    return x;
}

static inline void
w_stvec(uint64 x)
{
    asm volatile("csrw stvec, %0" :: "r"(x));
}

// scause - Supervisor Cause Register
static inline uint64
r_scause()
{
    uint64 x;
    asm volatile("csrr %0, scause" : "=r"(x));
    return x;
}

// stval - Supervisor Trap Value
static inline uint64
r_stval()
{
    uint64 x;
    asm volatile("csrr %0, stval" : "=r"(x));
    return x;
}

// sepc - Supervisor Exception Program Counter
static inline uint64
r_sepc()
{
    uint64 x;
    asm volatile("csrr %0, sepc" : "=r"(x));
    return x;
}

static inline void
w_sepc(uint64 x)
{
    asm volatile("csrw sepc, %0" :: "r"(x));
}

// sscratch - Supervisor Scratch Register
static inline uint64
r_sscratch()
{
    uint64 x;
    asm volatile("csrr %0, sscratch" : "=r"(x));
    return x;
}

static inline void
w_sscratch(uint64 x)
{
    asm volatile("csrw sscratch, %0" :: "r"(x));
}

// 机器模式CSR寄存器
// mstatus
static inline uint64
r_mstatus()
{
    uint64 x;
    asm volatile("csrr %0, mstatus" : "=r"(x));
    return x;
}

static inline void
w_mstatus(uint64 x)
{
    asm volatile("csrw mstatus, %0" :: "r"(x));
}

#define MSTATUS_MPP_MASK (3L << 11) // previous mode
#define MSTATUS_MPP_M (3L << 11)
#define MSTATUS_MPP_S (1L << 11)
#define MSTATUS_MPP_U (0L << 11)
#define MSTATUS_MIE (1L << 3)    // machine-mode interrupt enable

// mtvec
static inline uint64
r_mtvec()
{
    uint64 x;
    asm volatile("csrr %0, mtvec" : "=r"(x));
    return x;
}

static inline void
w_mtvec(uint64 x)
{
    asm volatile("csrw mtvec, %0" :: "r"(x));
}

// mepc
static inline uint64
r_mepc()
{
    uint64 x;
    asm volatile("csrr %0, mepc" : "=r"(x));
    return x;
}

static inline void
w_mepc(uint64 x)
{
    asm volatile("csrw mepc, %0" :: "r"(x));
}

// medeleg - Machine Exception Delegation
static inline uint64
r_medeleg()
{
    uint64 x;
    asm volatile("csrr %0, medeleg" : "=r"(x));
    return x;
}

static inline void
w_medeleg(uint64 x)
{
    asm volatile("csrw medeleg, %0" :: "r"(x));
}

// mideleg - Machine Interrupt Delegation
static inline uint64
r_mideleg()
{
    uint64 x;
    asm volatile("csrr %0, mideleg" : "=r"(x));
    return x;
}

static inline void
w_mideleg(uint64 x)
{
    asm volatile("csrw mideleg, %0" :: "r"(x));
}

// mie - Machine Interrupt Enable
static inline uint64
r_mie()
{
    uint64 x;
    asm volatile("csrr %0, mie" : "=r"(x));
    return x;
}

static inline void
w_mie(uint64 x)
{
    asm volatile("csrw mie, %0" :: "r"(x));
}

#define MIE_MEIE (1L << 11) // external
#define MIE_MTIE (1L << 7)  // timer
#define MIE_MSIE (1L << 3)  // software

// time - Machine Time
static inline uint64
r_time()
{
    uint64 x;
    asm volatile("rdtime %0" : "=r"(x));
    return x;
}

// 中断和异常代码
#define CAUSE_INTERRUPT (1L << 63)

// 异常代码
#define CAUSE_INSTRUCTION_MISALIGNED   0
#define CAUSE_INSTRUCTION_ACCESS_FAULT 1
#define CAUSE_ILLEGAL_INSTRUCTION      2
#define CAUSE_BREAKPOINT               3
#define CAUSE_LOAD_MISALIGNED          4
#define CAUSE_LOAD_ACCESS_FAULT        5
#define CAUSE_STORE_MISALIGNED         6
#define CAUSE_STORE_ACCESS_FAULT       7
#define CAUSE_USER_ECALL               8
#define CAUSE_SUPERVISOR_ECALL         9
#define CAUSE_MACHINE_ECALL            11
#define CAUSE_INSTRUCTION_PAGE_FAULT   12
#define CAUSE_LOAD_PAGE_FAULT          13
#define CAUSE_STORE_PAGE_FAULT         15

// 中断代码
#define IRQ_S_SOFT   1
#define IRQ_M_SOFT   3
#define IRQ_S_TIMER  5
#define IRQ_M_TIMER  7
#define IRQ_S_EXT    9
#define IRQ_M_EXT    11

// 开关中断
static inline void
intr_on()
{
    w_sstatus(r_sstatus() | SSTATUS_SIE);
}

static inline void
intr_off()
{
    w_sstatus(r_sstatus() & ~SSTATUS_SIE);
}

// 检查中断是否开启
static inline int
intr_get()
{
    uint64 x = r_sstatus();
    return (x & SSTATUS_SIE) != 0;
}


#endif // _RISCV_H_