//
// Created by laning on 2025/10/6.
//

#include "SuperBlock.h"

SuperBlock::SuperBlock()
{
    std::memset(this, 0, sizeof(SuperBlock));
}

SuperBlock::SuperBlock(uint32_t magic, uint32_t blockSize, uint32_t totalBlocks) {
    this->magic = magic;
    this->blockSize = blockSize;
    this->totalBlocks = totalBlocks;

    // 先初始化固定常量
    this->superBlockSize = 4096;
    this->iNodeSize = 128;

    this->totalInodes = totalBlocks / 4;  //计算总的inode数量，一般为总的块数/4，即65536个inode号，每个128字节，总共占用8MB空间，2048个块

    // 计算块开始位置
    this->blockBitmapStart = 1; //superBlock占用一个4KB的块，块位图从1开始
    this->inodeBitmapStart = blockBitmapStart + (totalBlocks / 8 / blockSize); //块位图占用totalBlocks/8/4096=8个块，inode位图从9开始
    this->inodeTableStart = inodeBitmapStart + (totalInodes / 8 / blockSize); //inode位图占用totalInodes/8/4096=2个块，inode表从11开始
    this->dataBlockStart = inodeTableStart + (totalInodes * iNodeSize / blockSize); //inode表占用totalInodes*128/4096=2048个块,data块从2059开始

    // 初始化空闲数量（格式化时全部空闲）
    this->freeInodes = totalInodes;
    this->freeBlocks = totalBlocks - dataBlockStart;
}
SuperBlock::~SuperBlock()
{

}
