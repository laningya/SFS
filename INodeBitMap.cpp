//
// Created by laning on 2025/10/7.
//

#include "INodeBitMap.h"

INodeBitMap::INodeBitMap()
{
    std::memset(this, 0, sizeof(INodeBitMap));
}
INodeBitMap::~INodeBitMap()
{

}
void INodeBitMap::setBit(size_t n)
{
    size_t byteIndex = n / 8;
    size_t bitIndex = n % 8;
    bitMap[byteIndex] |= (1 << bitIndex);
}
void INodeBitMap::clearBit(size_t n)
{
    size_t byteIndex = n / 8;
    size_t bitIndex = n % 8;
    bitMap[byteIndex] &= ~(1 << bitIndex);
}
bool INodeBitMap::getBit(size_t n)
{
    size_t byteIndex = n / 8;
    size_t bitIndex = n % 8;
    return (bitMap[byteIndex] >> bitIndex) & 1;
}
int INodeBitMap::findFirstFreeBit()
{
    for (size_t byteIndex = 0; byteIndex < TotalBlocks / 4 / 8; byteIndex++) {
        if (bitMap[byteIndex] != 0xFF) {  // 该字节有空闲位
            uint8_t byte = bitMap[byteIndex];
            // 使用位运算找到第一个0位的位置
            for (size_t bitIndex = 0; bitIndex < 8; bitIndex++) {
                if ((byte & (1 << bitIndex)) == 0) {
                    size_t n = byteIndex * 8 + bitIndex;
                    if (n < TotalBlocks / 4) {
                        return n;
                    }
                }
            }
        }
    }
    return -1;  // 没有空闲块
}