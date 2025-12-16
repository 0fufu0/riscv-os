/**
 * virtio.h - VirtIO块设备驱动头文件
 * 
 * 提供与QEMU virtio-blk设备的交互接口
 */

#ifndef _VIRTIO_H_
#define _VIRTIO_H_

#include "types.h"

// 前向声明
struct buf;

// VirtIO MMIO寄存器偏移
#define VIRTIO_MMIO_MAGIC_VALUE     0x000  // 魔数 'virt'
#define VIRTIO_MMIO_VERSION         0x004  // 版本号
#define VIRTIO_MMIO_DEVICE_ID       0x008  // 设备类型
#define VIRTIO_MMIO_VENDOR_ID       0x00c  // 供应商ID
#define VIRTIO_MMIO_DEVICE_FEATURES 0x010  // 设备特性
#define VIRTIO_MMIO_DRIVER_FEATURES 0x020  // 驱动特性
#define VIRTIO_MMIO_QUEUE_SEL       0x030  // 选择队列
#define VIRTIO_MMIO_QUEUE_NUM_MAX   0x034  // 队列最大长度
#define VIRTIO_MMIO_QUEUE_NUM       0x038  // 队列长度
#define VIRTIO_MMIO_QUEUE_READY     0x044  // 队列就绪 (Version 2)
#define VIRTIO_MMIO_QUEUE_PFN       0x040  // 队列页帧号 (Version 1)
#define VIRTIO_MMIO_QUEUE_NOTIFY    0x050  // 队列通知
#define VIRTIO_MMIO_INTERRUPT_STATUS 0x060 // 中断状态
#define VIRTIO_MMIO_INTERRUPT_ACK   0x064  // 中断确认
#define VIRTIO_MMIO_STATUS          0x070  // 设备状态
#define VIRTIO_MMIO_QUEUE_DESC_LOW  0x080  // 描述符表地址低32位
#define VIRTIO_MMIO_QUEUE_DESC_HIGH 0x084  // 描述符表地址高32位
#define VIRTIO_MMIO_QUEUE_AVAIL_LOW 0x090  // 可用环地址低32位
#define VIRTIO_MMIO_QUEUE_AVAIL_HIGH 0x094 // 可用环地址高32位
#define VIRTIO_MMIO_QUEUE_USED_LOW  0x0a0  // 已用环地址低32位
#define VIRTIO_MMIO_QUEUE_USED_HIGH 0x0a4  // 已用环地址高32位
#define VIRTIO_MMIO_CONFIG_GENERATION 0x0fc // 配置空间变化

// 设备状态位
#define VIRTIO_CONFIG_S_ACKNOWLEDGE 1
#define VIRTIO_CONFIG_S_DRIVER      2
#define VIRTIO_CONFIG_S_DRIVER_OK   4
#define VIRTIO_CONFIG_S_FEATURES_OK 8
#define VIRTIO_CONFIG_S_FAILED      0x80

// VirtIO块设备操作类型
#define VIRTIO_BLK_T_IN  0   // 读取
#define VIRTIO_BLK_T_OUT 1   // 写入

// 描述符标志
#define VRING_DESC_F_NEXT     1  // 有下一个描述符
#define VRING_DESC_F_WRITE    2  // 设备写入（对于设备是写，对于驱动是读）
#define VRING_DESC_F_INDIRECT 4  // 间接描述符

// VirtQueue大小
#define NUM 8  // 必须是2的幂

/**
 * VirtIO描述符
 */
struct virtq_desc {
    uint64 addr;
    uint32 len;
    uint16 flags;
    uint16 next;
};

/**
 * VirtIO可用环
 */
struct virtq_avail {
    uint16 flags;
    uint16 idx;
    uint16 ring[NUM];
    uint16 unused;
};

/**
 * VirtIO已用环元素
 */
struct virtq_used_elem {
    uint32 id;
    uint32 len;
};

/**
 * VirtIO已用环
 */
struct virtq_used {
    uint16 flags;
    uint16 idx;
    struct virtq_used_elem ring[NUM];
};

/**
 * VirtIO块请求
 * 注意：必须packed以避免编译器填充
 */
struct virtio_blk_req {
    uint32 type;
    uint32 reserved;
    uint64 sector;
} __attribute__((packed));

// VirtIO磁盘驱动函数
void virtio_disk_init(void);
void virtio_disk_rw(struct buf *b, int write);
void virtio_disk_intr(void);

#endif // _VIRTIO_H_
