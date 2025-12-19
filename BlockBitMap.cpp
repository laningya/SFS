//
// Created by laning on 2025/10/7.
//

#include "BlockBitMap.h"

BlockBitMap::BlockBitMap()
{
    // 初始化所有位为0
    std::memset(this, 0, sizeof(BlockBitMap));

    // 标记系统保留区域为已使用
    // 包括：SuperBlock + BlockBitMap + InodeBitMap + InodeTable
    uint32_t reservedBlocks = fsSuperBlock->dataBlockStart;

    for (uint32_t i = 0; i < reservedBlocks; i++) {
        setBit(i);
    }
}
BlockBitMap::~BlockBitMap()
{

}
void BlockBitMap::setBit(size_t n)
{
    size_t byteIndex = n / 8;
    size_t bitIndex = n % 8;
    bitMap[byteIndex] |= (1 << bitIndex);
}
void BlockBitMap::clearBit(size_t n)
{
    size_t byteIndex = n / 8;
    size_t bitIndex = n % 8;
    bitMap[byteIndex] &= ~(1 << bitIndex);
}
bool BlockBitMap::getBit(size_t n)
{
    size_t byteIndex = n / 8;
    size_t bitIndex = n % 8;
    return (bitMap[byteIndex] >> bitIndex) & 1;
}
int BlockBitMap::findFirstFreeBit()
{
    for (size_t byteIndex = 0; byteIndex < TotalBlocks / 8; byteIndex++) {
        if (bitMap[byteIndex] != 0xFF) {  // 该字节有空闲位
            uint8_t byte = bitMap[byteIndex];
            // 使用位运算找到第一个0位的位置
            for (size_t bitIndex = 0; bitIndex < 8; bitIndex++) {
                if ((byte & (1 << bitIndex)) == 0) {
                    size_t n = byteIndex * 8 + bitIndex;
                    if (n < TotalBlocks) {
                        return n;
                    }
                }
            }
        }
    }
    return -1;  // 没有空闲块
}