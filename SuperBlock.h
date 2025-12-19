//
// Created by laning on 2025/10/6.
//

#ifndef FS_SUPERBLOCK_H
#define FS_SUPERBLOCK_H

#include <cstdint>
#include <cstring>
#define Magic 2025107
#define BlockSize 4096
#define TotalBlocks 262144
#define SuperBlockSize 4096
#define INodeSize 128


class SuperBlock {
    public:
        uint32_t magic;           // 魔数
        uint32_t blockSize;       // 块大小
        uint32_t totalBlocks;     // 总块数
        uint32_t freeBlocks;      // 空闲块数
        uint32_t totalInodes;     // 总 inode 数
        uint32_t freeInodes;      // 空闲 inode 数
        uint32_t blockBitmapStart;// 块位图起始块号
        uint32_t inodeBitmapStart;// inode 位图起始块号
        uint32_t inodeTableStart; // inode 表起始块号
        uint32_t dataBlockStart;  // 数据区起始块号
        uint32_t superBlockSize;  // 超级块大小
        uint32_t iNodeSize;       // inode大小
        uint8_t padding[4048];    // 4KB对齐填充块
        SuperBlock();
        SuperBlock(uint32_t magic, uint32_t blockSize, uint32_t totalBlocks);
        ~SuperBlock();
};


#endif //FS_SUPERBLOCK_H