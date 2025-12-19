//
// Created by laning on 2025/10/6.
//

#include "BlockOperate.h"

BlockOperate::BlockOperate()
{

}
BlockOperate::~BlockOperate()
{

}
int BlockOperate::SuperBlockInit(int fd)
{
    SuperBlock* initSuperBlock = new SuperBlock(Magic,BlockSize,TotalBlocks);
    ssize_t n = pwrite(fd, initSuperBlock, SuperBlockSize, 0);
    if (n == -1) {
        perror("pwrite");
        delete initSuperBlock;
        return -1;
    }
    delete initSuperBlock;
    return 0;
}
int BlockOperate::SuperBlockRead(int fd)
{
    ssize_t n = pread(fd, fsSuperBlock , SuperBlockSize, 0);
    if (n == -1) {
        perror("pread");
        cout << 1 << endl;
        return -1;
    }
    return 0;
}
int BlockOperate::SuperBlockWrite(int fd)
{
    ssize_t n = pwrite(fd, fsSuperBlock, SuperBlockSize, 0);
    if (n == -1) {
        perror("pwrite");
        return -1;
    }
    return 0;
}

int BlockOperate::BlockBitMapInit(int fd)
{
    BlockBitMap* initBlockBitMap = new BlockBitMap();
    ssize_t n = pwrite(fd, initBlockBitMap,TotalBlocks / 8, fsSuperBlock->blockBitmapStart * BlockSize);
    if (n == -1) {
        perror("pwrite");
        delete initBlockBitMap;
        return -1;
    }
    delete initBlockBitMap;
    return 0;
}
int BlockOperate::BlockBitMapRead(int fd, BlockBitMap* BlockBitMapBuff)
{
    ssize_t n = pread(fd, BlockBitMapBuff , TotalBlocks / 8, fsSuperBlock->blockBitmapStart * BlockSize);
    if (n == -1) {
        perror("pread");
        return -1;
    }
    return 0;
}
int BlockOperate::BlockBitMapWrite(int fd, BlockBitMap* BlockBitMapBuff)
{
    ssize_t n = pwrite(fd, BlockBitMapBuff, TotalBlocks / 8, fsSuperBlock->blockBitmapStart * BlockSize);
    if (n == -1) {
        perror("pwrite");
        return -1;
    }
    return 0;
}

int BlockOperate::INodeBitMapInit(int fd)
{
    INodeBitMap* initINodeBitMap = new INodeBitMap();
    ssize_t n = pwrite(fd, initINodeBitMap,TotalBlocks /4 / 8, fsSuperBlock->inodeBitmapStart * BlockSize);
    if (n == -1) {
        perror("pwrite");
        delete initINodeBitMap;
        return -1;
    }
    delete initINodeBitMap;
    return 0;
}
int BlockOperate::INodeBitMapRead(int fd, INodeBitMap* INodeBitMapBuff)
{
    ssize_t n = pread(fd, INodeBitMapBuff , TotalBlocks / 4 / 8, fsSuperBlock->inodeBitmapStart * BlockSize);
    if (n == -1) {
        perror("pread");
        return -1;
    }
    return 0;
}

int BlockOperate::INodeBitMapWrite(int fd, INodeBitMap* INodeBitMapBuff)
{
    ssize_t n = pwrite(fd, INodeBitMapBuff, TotalBlocks / 4 / 8, fsSuperBlock->inodeBitmapStart * BlockSize);
    if (n == -1) {
        perror("pwrite");
        return -1;
    }
    return 0;
}

int BlockOperate::INodeInit(int fd, size_t n)
{
    INode* initINode = new INode();
    ssize_t m = pwrite(fd, initINode,fsSuperBlock->iNodeSize, fsSuperBlock->inodeTableStart * BlockSize + n * fsSuperBlock->iNodeSize);
    if (m == -1) {
        perror("pwrite");
        delete initINode;
        return -1;
    }
    delete initINode;
    return 0;
}
int BlockOperate::INodeRead(int fd, INode* INodeBuff, size_t n)
{
    ssize_t m = pread(fd, INodeBuff ,fsSuperBlock->iNodeSize, fsSuperBlock->inodeTableStart * BlockSize + n * fsSuperBlock->iNodeSize);
    if (m == -1) {
        perror("pread");
        return -1;
    }
    return 0;
}
int BlockOperate::INodeWrite(int fd, const INode* INodeBuff, size_t n)
{
    ssize_t m = pwrite(fd, INodeBuff ,fsSuperBlock->iNodeSize, fsSuperBlock->inodeTableStart * BlockSize + n * fsSuperBlock->iNodeSize);
    if (m == -1) {
        perror("pwrite");
        return -1;
    }
    return 0;
}

int BlockOperate::DataBlockInit(int fd, size_t n)
{
    // 创建一个全零的缓冲区
    uint8_t zeroBuffer[BlockSize];
    memset(zeroBuffer, 0, BlockSize);
    // 写入磁盘
    ssize_t m = pwrite(fd, zeroBuffer, BlockSize, n * BlockSize);
    if (m == -1) {
        perror("pwrite");
        return -1;
    }
    return 0;
}
int BlockOperate::DataBlockRead(int fd, void* DataBlockBuff, size_t n)
{
    ssize_t m = pread(fd, DataBlockBuff ,BlockSize, n * BlockSize);
    if (m == -1) {
        perror("pread");
        return -1;
    }
    return 0;
}
int BlockOperate::DataBlockWrite(int fd, const void* DataBlockBuff, size_t n)
{
    ssize_t m = pwrite(fd, DataBlockBuff ,BlockSize, n * BlockSize);
    if (m == -1) {
        perror("pwrite");
        return -1;
    }
    return 0;
}