//
// Created by laning on 2025/10/7.
//

#ifndef FS_BLOCKBITMAP_H
#define FS_BLOCKBITMAP_H
#include "SuperBlock.h"

extern SuperBlock* fsSuperBlock;

class BlockBitMap
{
    public:
        uint8_t bitMap[TotalBlocks / 8];
        BlockBitMap();
        ~BlockBitMap();
        void setBit(size_t n);
        void clearBit(size_t n);
        bool getBit(size_t n);
        int findFirstFreeBit();
};


#endif //FS_BLOCKBITMAP_H