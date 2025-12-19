//
// Created by laning on 2025/10/7.
//

#ifndef FS_INODEBITMAP_H
#define FS_INODEBITMAP_H
#include <cstdint>
#include <cstring>

#include "SuperBlock.h"


class INodeBitMap
{
        public:
            uint8_t bitMap[TotalBlocks / 4 / 8];
            INodeBitMap();
            ~INodeBitMap();
            void setBit(size_t n);
            void clearBit(size_t n);
            bool getBit(size_t n);
            int findFirstFreeBit();
};

#endif //FS_INODEBITMAP_H