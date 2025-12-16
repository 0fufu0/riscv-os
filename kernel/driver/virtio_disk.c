/**
 * virtio_disk.c - VirtIO块设备驱动实现
 * 
 * 通过MMIO与QEMU的virtio-blk设备通信，实现磁盘I/O
 */

#include "types.h"
#include "param.h"
#include "defs.h"
#include "mm/memlayout.h"
#include "mm/vm.h"
#include "driver/virtio.h"
#include "fs/bio.h"
#include "sync/spinlock.h"
#include "lib/printf.h"

// VirtIO磁盘MMIO基地址 (QEMU virt machine)
#define VIRTIO0 0x10001000
#define VIRTIO0_IRQ 1

// 磁盘操作信息
struct disk_info {
    struct virtq_desc *desc;
    struct virtq_avail *avail;
    struct virtq_used *used;
    
    char free[NUM];              // 描述符是否空闲
    uint16 used_idx;             // 我们查看过的used环索引
    
    // 每个描述符对应的信息
    struct {
        struct buf *b;
        char status;
    } info[NUM];
    
    struct virtio_blk_req ops[NUM];
    
    struct spinlock vdisk_lock;
} disk;

static uint32* R(int reg) {
    return (uint32*)(VIRTIO0 + reg);
}

/**
 * 初始化VirtIO磁盘设备
 */
void virtio_disk_init(void) {
    uint32 status = 0;
    
    initlock(&disk.vdisk_lock, "virtio_disk");
    
    // 检查是否为VirtIO设备
    uint32 magic = *R(VIRTIO_MMIO_MAGIC_VALUE);
    uint32 version = *R(VIRTIO_MMIO_VERSION);
    uint32 device_id = *R(VIRTIO_MMIO_DEVICE_ID);
    uint32 vendor_id = *R(VIRTIO_MMIO_VENDOR_ID);
    
    printf("[VIRTIO] Found device: version=%d\n", version);
    
    if (magic != 0x74726976 ||
        version < 1 ||
        device_id != 2 ||
        vendor_id != 0x554d4551) {
        panic("virtio disk not found");
    }
    
    // 重置设备
    *R(VIRTIO_MMIO_STATUS) = status;
    
    // 设置ACKNOWLEDGE状态位
    status |= VIRTIO_CONFIG_S_ACKNOWLEDGE;
    *R(VIRTIO_MMIO_STATUS) = status;
    
    // 设置DRIVER状态位
    status |= VIRTIO_CONFIG_S_DRIVER;
    *R(VIRTIO_MMIO_STATUS) = status;
    
    // 协商特性
    uint64 features = *R(VIRTIO_MMIO_DEVICE_FEATURES);
    features &= ~(1 << 0);  // VIRTIO_BLK_F_RO
    features &= ~(1 << 1);  // VIRTIO_BLK_F_SCSI
    features &= ~(1 << 2);  // VIRTIO_BLK_F_CONFIG_WCE
    features &= ~(1 << 5);  // VIRTIO_BLK_F_MQ
    features &= ~(1 << 11); // VIRTIO_RING_F_EVENT_IDX
    features &= ~(1 << 28); // VIRTIO_F_RING_INDIRECT_DESC
    *R(VIRTIO_MMIO_DRIVER_FEATURES) = features;
    
    // 设置FEATURES_OK
    status |= VIRTIO_CONFIG_S_FEATURES_OK;
    *R(VIRTIO_MMIO_STATUS) = status;
    
    // 重新读取确认
    status = *R(VIRTIO_MMIO_STATUS);
    if (!(status & VIRTIO_CONFIG_S_FEATURES_OK))
        panic("virtio disk FEATURES_OK failed");
    
    // 初始化队列0
    *R(VIRTIO_MMIO_QUEUE_SEL) = 0;
    
    // 确保队列未在使用
    if (*R(VIRTIO_MMIO_QUEUE_READY))
        panic("virtio disk queue already in use");
    
    // 检查最大队列大小
    uint32 max = *R(VIRTIO_MMIO_QUEUE_NUM_MAX);
    if (max == 0)
        panic("virtio disk has no queue 0");
    if (max < NUM)
        panic("virtio disk queue too small");
    
    // 分配并初始化队列
    
    if (version == 1) {
        // Version 1: Legacy interface - CRITICAL!
        // 必须使用QUEUE_PFN寄存器，而不是QUEUE_DESC_LOW等寄存器！
        // 队列布局必须在连续内存中
        
        // 分配2个连续页面
        char *page1 = (char*)alloc_page();
        char *page2 = (char*)alloc_page();
        
        if (!page1 || !page2)
            panic("virtio: alloc_page failed");
        
        // 检查是否连续
        char *queue_mem;
        if ((uint64)page2 == (uint64)page1 + PAGE_SIZE) {
            queue_mem = page1;
        } else if ((uint64)page1 == (uint64)page2 + PAGE_SIZE) {
            queue_mem = page2;
        } else {
            char *page3 = (char*)alloc_page();
            if (!page3)
                panic("virtio: alloc_page failed");
            
            if ((uint64)page3 == (uint64)page2 + PAGE_SIZE) {
                queue_mem = page2;
            } else if ((uint64)page2 == (uint64)page3 + PAGE_SIZE) {
                queue_mem = page3;
            } else {
                panic("virtio: no consecutive pages");
            }
        }
        
        memset(queue_mem, 0, PAGE_SIZE * 2);
        
        // VirtIO 0.9.5规范的队列布局
        disk.desc = (struct virtq_desc*)queue_mem;
        disk.avail = (struct virtq_avail*)(queue_mem + NUM * 16);
        disk.used = (struct virtq_used*)(queue_mem + 4096);
    } else {
        // Version 2: Modern interface
        disk.desc = (struct virtq_desc*)alloc_page();
        disk.avail = (struct virtq_avail*)alloc_page();
        disk.used = (struct virtq_used*)alloc_page();
        
        if (!disk.desc || !disk.avail || !disk.used)
            panic("virtio disk alloc_page failed");
        
        memset(disk.desc, 0, PAGE_SIZE);
        memset(disk.avail, 0, PAGE_SIZE);
        memset(disk.used, 0, PAGE_SIZE);
    }
    
    // 设置队列大小
    *R(VIRTIO_MMIO_QUEUE_NUM) = NUM;
    
    // 写入队列地址
    
    if (version == 1) {
        // Version 1: 使用QUEUE_PFN寄存器
        uint64 pfn = (uint64)disk.desc >> 12;
        *R(VIRTIO_MMIO_QUEUE_PFN) = pfn;
    } else {
        // Version 2: 使用QUEUE_DESC_LOW等寄存器
        *R(VIRTIO_MMIO_QUEUE_DESC_LOW) = (uint64)disk.desc;
        *R(VIRTIO_MMIO_QUEUE_DESC_HIGH) = (uint64)disk.desc >> 32;
        *R(VIRTIO_MMIO_QUEUE_AVAIL_LOW) = (uint64)disk.avail;
        *R(VIRTIO_MMIO_QUEUE_AVAIL_HIGH) = (uint64)disk.avail >> 32;
        *R(VIRTIO_MMIO_QUEUE_USED_LOW) = (uint64)disk.used;
        *R(VIRTIO_MMIO_QUEUE_USED_HIGH) = (uint64)disk.used >> 32;
    
        // 队列就绪 (仅Version 2需要)
        *R(VIRTIO_MMIO_QUEUE_READY) = 0x1;
    }
    
    //  所有描述符初始为空闲
    for (int i = 0; i < NUM; i++)
        disk.free[i] = 1;
    
    // 初始化avail和used的flags
    disk.avail->flags = 0;
    disk.avail->idx = 0;
    disk.used->flags = 0;
    disk.used->idx = 0;
    
    // 设置DRIVER_OK，设备可以开始工作
    status |= VIRTIO_CONFIG_S_DRIVER_OK;
    *R(VIRTIO_MMIO_STATUS) = status;
    
    printf("[VIRTIO] Disk init OK\n");
}

/**
 * 分配3个描述符（请求、数据、状态）
 */
static int alloc_desc() {
    for (int i = 0; i < NUM; i++) {
        if (disk.free[i]) {
            disk.free[i] = 0;
            return i;
        }
    }
    return -1;
}

/**
 * 释放描述符
 */
static void free_desc(int i) {
    if (i >= NUM)
        panic("free_desc 1");
    if (disk.free[i])
        panic("free_desc 2");
    disk.desc[i].addr = 0;
    disk.desc[i].len = 0;
    disk.desc[i].flags = 0;
    disk.desc[i].next = 0;
    disk.free[i] = 1;
}

/**
 * 释放描述符链
 */
static void free_chain(int i) {
    while (1) {
        int flag = disk.desc[i].flags;
        int nxt = disk.desc[i].next;
        free_desc(i);
        if (flag & VRING_DESC_F_NEXT)
            i = nxt;
        else
            break;
    }
}

/**
 * 执行磁盘读写操作
 * write=0表示读，write=1表示写
 */
void virtio_disk_rw(struct buf *b, int write) {
    uint64 sector = b->blockno * (BSIZE / 512);
    
    acquire(&disk.vdisk_lock);
    
    // 分配3个描述符
    int idx[3];
    while (1) {
        if ((idx[0] = alloc_desc()) >= 0 &&
            (idx[1] = alloc_desc()) >= 0 &&
            (idx[2] = alloc_desc()) >= 0) {
            break;
        }
        panic("virtio_disk_rw: out of descriptors");
    }
    
    // 格式化第一个描述符：请求头
    struct virtio_blk_req *buf0 = &disk.ops[idx[0]];
    if (write)
        buf0->type = VIRTIO_BLK_T_OUT;
    else
        buf0->type = VIRTIO_BLK_T_IN;
    buf0->reserved = 0;
    buf0->sector = sector;
    
    disk.desc[idx[0]].addr = (uint64)buf0;
    disk.desc[idx[0]].len = sizeof(struct virtio_blk_req);
    disk.desc[idx[0]].flags = VRING_DESC_F_NEXT;
    disk.desc[idx[0]].next = idx[1];
    
    // 第二个描述符：数据
    disk.desc[idx[1]].addr = (uint64)b->data;
    disk.desc[idx[1]].len = BSIZE;
    if (write)
        disk.desc[idx[1]].flags = 0;  // 设备读取
    else
        disk.desc[idx[1]].flags = VRING_DESC_F_WRITE;  // 设备写入
    disk.desc[idx[1]].flags |= VRING_DESC_F_NEXT;
    disk.desc[idx[1]].next = idx[2];
    
    // 第三个描述符：状态
    disk.info[idx[0]].status = 0xff;  // 设备将写入0成功，1失败
    disk.desc[idx[2]].addr = (uint64)&disk.info[idx[0]].status;
    disk.desc[idx[2]].len = 1;
    disk.desc[idx[2]].flags = VRING_DESC_F_WRITE;
    disk.desc[idx[2]].next = 0;
    
    // 记录buf以便中断处理
    b->disk = 1;
    disk.info[idx[0]].b = b;
    
    // 将头描述符添加到可用环
    disk.avail->ring[disk.avail->idx % NUM] = idx[0];
    
    __sync_synchronize();
    
    // 更新avail->idx告诉设备新请求可用
    disk.avail->idx += 1;
    
    __sync_synchronize();
    
    // 通知设备
    *R(VIRTIO_MMIO_QUEUE_NOTIFY) = 0;
    
    // 等待设备完成（轮询方式）
    int timeout = 0;
    while (b->disk == 1) {
        __sync_synchronize();
        if (disk.used_idx != disk.used->idx) {
            __sync_synchronize();
            int id = disk.used->ring[disk.used_idx % NUM].id;
            
            if (disk.info[id].status != 0) {
                panic("virtio_disk_rw: I/O error");
            }
            
            struct buf *buf = disk.info[id].b;
            buf->disk = 0;  // 完成标志
            disk.used_idx += 1;
        }
        
        // 添加超时检查
        if (++timeout > 100000) {
            panic("virtio timeout");
        }
    }
    
    disk.info[idx[0]].b = 0;
    free_chain(idx[0]);
    
    release(&disk.vdisk_lock);
}

/**
 * VirtIO磁盘中断处理
 */
void virtio_disk_intr(void) {
    acquire(&disk.vdisk_lock);
    
    // 确认中断
    *R(VIRTIO_MMIO_INTERRUPT_ACK) = *R(VIRTIO_MMIO_INTERRUPT_STATUS) & 0x3;
    
    __sync_synchronize();
    
    // 处理已完成的请求
    while (disk.used_idx != disk.used->idx) {
        __sync_synchronize();
        int id = disk.used->ring[disk.used_idx % NUM].id;
        
        if (disk.info[id].status != 0)
            panic("virtio_disk_intr status");
        
        struct buf *b = disk.info[id].b;
        b->disk = 0;  // 完成标志
        disk.used_idx += 1;
    }
    
    release(&disk.vdisk_lock);
}
