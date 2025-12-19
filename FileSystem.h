//
// Created by laning on 2025/10/12.
//

#ifndef FS_FILESYSTEM_H
#define FS_FILESYSTEM_H

#include <string>
#include <vector>
#include <fcntl.h>
#include <unistd.h>
#include "SuperBlock.h"
#include "BlockBitMap.h"
#include "INodeBitMap.h"
#include "INode.h"
#include "BlockOperate.h"

extern SuperBlock* fsSuperBlock;

class FileSystem
{
private:
    int fd;                          // 磁盘镜像文件描述符
    std::string diskPath;            // 磁盘镜像路径
    BlockBitMap* blockBitMap;        // 块位图缓存
    INodeBitMap* inodeBitMap;        // INode位图缓存
    bool mounted;                    // 挂载状态标志

    // 内部辅助函数
    int findFileINode(const std::string& filename);  // 查找文件的INode索引
    int allocateINode();                              // 分配空闲INode
    int allocateBlock();                              // 分配空闲数据块
    void freeINode(int inodeIndex);                   // 释放INode
    void freeBlock(int blockIndex);                   // 释放数据块

    // 间接块辅助函数
    int getBlockNumber(const INode* inode, uint32_t logicalBlock);  // 获取逻辑块号对应的物理块号
    int allocateBlockForFile(INode* inode, uint32_t logicalBlock);  // 为文件分配指定逻辑块
    void freeIndirectBlocks(uint32_t blockNum, int level);          // 递归释放间接块

public:
    FileSystem(const std::string& diskPath = "./disk.img");
    ~FileSystem();

    // 文件系统管理
    int mount();                                      // 挂载文件系统（读取元数据）
    int format();                                     // 格式化文件系统


    // 文件操作
    int createFile(const std::string& filename);                     // 创建文件
    int deleteFile(const std::string& filename);                     // 删除文件
    int writeFile(const std::string& filename, const std::string& content);  // 写文件
    std::string readFile(const std::string& filename);               // 读文件
    int renameFile(const std::string& oldName, const std::string& newName);  // 重命名文件

    // 文件查询
    int listFiles();                                  // 列出所有文件
    int statFile(const std::string& filename);        // 显示文件详细信息
    int diskInfo();                                   // 显示磁盘空间信息
};

#endif //FS_FILESYSTEM_H