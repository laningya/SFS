//
// Created by laning on 2025/10/6.
//

#ifndef FS_INODE_H
#define FS_INODE_H
#include <cstdint>
#include <cstring>


class INode
{
    public:
        char fileName[32];          // 文件名称
        uint32_t size;              // 文件大小（字节）
        uint32_t blocks;            // 占用的块数
        // uint32_t createTime;        // 文件创建时间
        // uint32_t modifyTime;        // 文件修改时间
        uint32_t direct[12];        // 12个直接块指针 (12 × 4KB = 48KB)
        uint32_t indirect;          // 一级间接块指针 (1024 × 4KB = 4MB)
        uint32_t doubleIndirect;    // 二级间接块指针 (1024 × 1024 × 4KB = 4GB)
        uint32_t tripleIndirect;    // 三级间接块指针 (1024 × 1024 × 1024 × 4KB = 4TB)
        uint8_t padding[28];        // 填充至 128 字节 (32+4+4+12*4+4+4+4+28=128)
        INode();
};


#endif //FS_INODE_H