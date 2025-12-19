//
// Created by laning on 2025/10/12.
//

#include "FileSystem.h"
#include <iostream>
#include <cstring>

FileSystem::FileSystem(const std::string& diskPath) : diskPath(diskPath), mounted(false)
{
    fd = open(diskPath.c_str(), O_RDWR);
    if (fd == -1)
    {
        perror("open");
        return;
    }
    // 只分配内存，不读取磁盘数据
    blockBitMap = new BlockBitMap();
    inodeBitMap = new INodeBitMap();
}
FileSystem::~FileSystem()
{
    delete blockBitMap;
    delete inodeBitMap;
    close(fd);
}

// ========== 文件系统管理 ==========

int FileSystem::mount()
{
    if (mounted) {
        std::cout << "文件系统已经挂载" << std::endl;
        return 0;
    }

    std::cout << "正在挂载文件系统..." << std::endl;

    // 读取超级块
    if (BlockOperate::SuperBlockRead(fd) == -1) {
        std::cerr << "读取超级块失败" << std::endl;
        return -1;
    }

    // 验证魔数
    if (fsSuperBlock->magic != Magic) {
        std::cerr << "无效的文件系统（魔数不匹配）" << std::endl;
        return -1;
    }

    // 读取块位图
    if (BlockOperate::BlockBitMapRead(fd, blockBitMap) == -1) {
        std::cerr << "读取块位图失败" << std::endl;
        return -1;
    }

    // 读取INode位图
    if (BlockOperate::INodeBitMapRead(fd, inodeBitMap) == -1) {
        std::cerr << "读取INode位图失败" << std::endl;
        return -1;
    }

    mounted = true;
    std::cout << "文件系统挂载成功!" << std::endl;
    return 0;
}

int FileSystem::format()
{
    std::cout << "正在格式化文件系统..." << std::endl;


    // 初始化超级块
    if (BlockOperate::SuperBlockInit(fd) == -1) {
        std::cerr << "初始化超级块失败" << std::endl;
        return -1;
    }

    // 读取超级块到全局变量（后续的位图初始化需要用到）
    if (BlockOperate::SuperBlockRead(fd) == -1) {
        std::cerr << "读取超级块失败" << std::endl;
        return -1;
    }

    // 初始化块位图
    if (BlockOperate::BlockBitMapInit(fd) == -1) {
        std::cerr << "初始化块位图失败" << std::endl;
        return -1;
    }

    // 初始化INode位图
    if (BlockOperate::INodeBitMapInit(fd) == -1) {
        std::cerr << "初始化INode位图失败" << std::endl;
        return -1;
    }

    std::cout << "文件系统格式化完成!" << std::endl;

    // 格式化后自动挂载文件系统
    mounted=false;
    return mount();
}


// ========== 文件操作 ==========

int FileSystem::createFile(const std::string& filename)
{
    if (!mounted) {
        std::cerr << "文件系统未挂载" << std::endl;
        return -1;
    }

    if (filename.length() >= 32) {
        std::cerr << "文件名过长（最大31字符）" << std::endl;
        return -1;
    }

    // 检查文件是否已存在
    if (findFileINode(filename) != -1) {
        std::cerr << "文件已存在: " << filename << std::endl;
        return -1;
    }

    // 分配INode
    int inodeIndex = allocateINode();
    if (inodeIndex == -1) {
        std::cerr << "没有空闲的INode" << std::endl;
        return -1;
    }

    // 创建INode
    INode* newINode = new INode();
    strncpy(newINode->fileName, filename.c_str(), 31);
    newINode->fileName[31] = '\0';
    newINode->size = 0;
    newINode->blocks = 0;
    // 初始化所有块指针为0
    for (int i = 0; i < 12; i++) {
        newINode->direct[i] = 0;
    }
    newINode->indirect = 0;
    newINode->doubleIndirect = 0;
    newINode->tripleIndirect = 0;

    // 写入磁盘
    if (BlockOperate::INodeWrite(fd, newINode, inodeIndex) == -1) {
        std::cerr << "写入INode失败" << std::endl;
        freeINode(inodeIndex);
        delete newINode;
        return -1;
    }

    delete newINode;

    std::cout << "文件创建成功: " << filename << std::endl;
    return 0;
}

int FileSystem::deleteFile(const std::string& filename)
{
    if (!mounted) {
        std::cerr << "文件系统未挂载" << std::endl;
        return -1;
    }

    // 查找文件
    int inodeIndex = findFileINode(filename);
    if (inodeIndex == -1) {
        std::cerr << "文件不存在: " << filename << std::endl;
        return -1;
    }

    // 读取INode
    INode* inode = new INode();
    if (BlockOperate::INodeRead(fd, inode, inodeIndex) == -1) {
        std::cerr << "读取INode失败" << std::endl;
        delete inode;
        return -1;
    }

    // 释放所有数据块
    // 1. 释放直接块
    for (uint32_t i = 0; i < 12; i++) {
        if (inode->direct[i] != 0) {
            freeBlock(inode->direct[i]);
        }
    }

    // 2. 释放一级间接块及其指向的数据块
    if (inode->indirect != 0) {
        freeIndirectBlocks(inode->indirect, 1);
    }

    // 3. 释放二级间接块及其所有子块
    if (inode->doubleIndirect != 0) {
        freeIndirectBlocks(inode->doubleIndirect, 2);
    }

    // 4. 释放三级间接块及其所有子块
    if (inode->tripleIndirect != 0) {
        freeIndirectBlocks(inode->tripleIndirect, 3);
    }

    // 释放INode
    freeINode(inodeIndex);

    delete inode;

    std::cout << "文件删除成功: " << filename << std::endl;
    return 0;
}

int FileSystem::writeFile(const std::string& filename, const std::string& content)
{
     if (!mounted) {
         std::cerr << "文件系统未挂载" << std::endl;
         return -1;
     }

    // 查找文件
    int inodeIndex = findFileINode(filename);
    if (inodeIndex == -1) {
        std::cerr << "文件不存在: " << filename << std::endl;
        return -1;
    }

    // 读取INode
    INode* inode = new INode();
    if (BlockOperate::INodeRead(fd, inode, inodeIndex) == -1) {
        std::cerr << "读取INode失败" << std::endl;
        delete inode;
        return -1;
    }

    // 释放旧的数据块（清空文件）
    // 1. 释放直接块
    for (uint32_t i = 0; i < 12; i++) {
        if (inode->direct[i] != 0) {
            freeBlock(inode->direct[i]);
            inode->direct[i] = 0;
        }
    }
    // 2. 释放间接块
    if (inode->indirect != 0) {
        freeIndirectBlocks(inode->indirect, 1);
        inode->indirect = 0;
    }
    if (inode->doubleIndirect != 0) {
        freeIndirectBlocks(inode->doubleIndirect, 2);
        inode->doubleIndirect = 0;
    }
    if (inode->tripleIndirect != 0) {
        freeIndirectBlocks(inode->tripleIndirect, 3);
        inode->tripleIndirect = 0;
    }

    // 计算需要的块数
    uint32_t contentSize = content.size();
    uint32_t blocksNeeded = (contentSize + fsSuperBlock->blockSize - 1) / fsSuperBlock->blockSize;

    // 计算最大支持的块数 (12 + 1024 + 1024*1024 + 1024*1024*1024)
    const uint32_t PTRS_PER_BLOCK = fsSuperBlock->blockSize / sizeof(uint32_t);
    const uint32_t MAX_BLOCKS = 12 + PTRS_PER_BLOCK + PTRS_PER_BLOCK * PTRS_PER_BLOCK +
                                 PTRS_PER_BLOCK * PTRS_PER_BLOCK * PTRS_PER_BLOCK;

    if (blocksNeeded > MAX_BLOCKS) {
        std::cerr << "文件太大，超过最大块数限制" << std::endl;
        delete inode;
        return -1;
    }

    // 分配并写入数据块
    for (uint32_t i = 0; i < blocksNeeded; i++) {
        // 使用新的间接块分配函数
        int blockIndex = allocateBlockForFile(inode, i);
        if (blockIndex == -1) {
            std::cerr << "分配数据块失败" << std::endl;
            delete inode;
            return -1;
        }

        // 准备要写入的数据
        char buffer[fsSuperBlock->blockSize];
        memset(buffer, 0, fsSuperBlock->blockSize);

        uint32_t offset = i * fsSuperBlock->blockSize;
        uint32_t bytesToWrite = std::min(fsSuperBlock->blockSize, contentSize - offset);
        memcpy(buffer, content.c_str() + offset, bytesToWrite);

        // 写入数据块
        if (BlockOperate::DataBlockWrite(fd, buffer, blockIndex) == -1) {
            std::cerr << "写入数据块失败" << std::endl;
            delete inode;
            return -1;
        }
    }

    // 更新INode信息
    inode->size = contentSize;
    inode->blocks = blocksNeeded;

    // 写回INode
    if (BlockOperate::INodeWrite(fd, inode, inodeIndex) == -1) {
        std::cerr << "写入INode失败" << std::endl;
        delete inode;
        return -1;
    }

    delete inode;

    // 更新超级块
    BlockOperate::SuperBlockWrite(fd);

    std::cout << "文件写入成功: " << filename << " (" << contentSize << " 字节)" << std::endl;
    return 0;
}

std::string FileSystem::readFile(const std::string& filename)
{
    // if (!mounted) {
    //     std::cerr << "文件系统未挂载" << std::endl;
    //     return "";
    // }

    // 查找文件
    int inodeIndex = findFileINode(filename);
    if (inodeIndex == -1) {
        std::cerr << "文件不存在: " << filename << std::endl;
        return "";
    }

    // 读取INode
    INode* inode = new INode();
    if (BlockOperate::INodeRead(fd, inode, inodeIndex) == -1) {
        std::cerr << "读取INode失败" << std::endl;
        delete inode;
        return "";
    }

    // 读取所有数据块
    std::string content;
    content.reserve(inode->size);

    uint32_t blocksToRead = inode->blocks;
    for (uint32_t i = 0; i < blocksToRead; i++) {
        // 使用getBlockNumber获取物理块号
        int blockNum = getBlockNumber(inode, i);
        if (blockNum == 0) {
            std::cerr << "读取块号失败: 逻辑块 " << i << std::endl;
            delete inode;
            return "";
        }

        char buffer[fsSuperBlock->blockSize];
        if (BlockOperate::DataBlockRead(fd, buffer, blockNum) == -1) {
            std::cerr << "读取数据块失败" << std::endl;
            delete inode;
            return "";
        }

        // 计算这个块应该读取多少字节
        uint32_t bytesToRead = std::min(fsSuperBlock->blockSize, inode->size - (uint32_t)content.size());
        content.append(buffer, bytesToRead);
    }

    delete inode;
    return content;
}

// ========== 文件查询 ==========

int FileSystem::listFiles()
{
    // if (!mounted) {
    //     std::cerr << "文件系统未挂载" << std::endl;
    //     return -1;
    // }

    std::cout << "文件列表:" << std::endl;
    std::cout << "----------------------------------------" << std::endl;
    std::cout << "文件名\t\t\t大小(字节)" << std::endl;
    std::cout << "----------------------------------------" << std::endl;

    int fileCount = 0;

    // 遍历所有INode
    for (uint32_t i = 0; i < fsSuperBlock->totalInodes; i++) {
        // 检查INode是否被使用
        if (inodeBitMap->getBit(i) == 1) {
            INode* inode = new INode();
            if (BlockOperate::INodeRead(fd, inode, i) == -1) {
                delete inode;
                continue;
            }

            std::cout << inode->fileName << "\t\t\t" << inode->size << std::endl;
            fileCount++;

            delete inode;
        }
    }

    std::cout << "----------------------------------------" << std::endl;
    std::cout << "共 " << fileCount << " 个文件" << std::endl;

    return 0;
}

int FileSystem::statFile(const std::string& filename)
{
    if (!mounted) {
        std::cerr << "文件系统未挂载" << std::endl;
        return -1;
    }

    // 查找文件
    int inodeIndex = findFileINode(filename);
    if (inodeIndex == -1) {
        std::cerr << "文件不存在: " << filename << std::endl;
        return -1;
    }

    // 读取INode
    INode* inode = new INode();
    if (BlockOperate::INodeRead(fd, inode, inodeIndex) == -1) {
        std::cerr << "读取INode失败" << std::endl;
        delete inode;
        return -1;
    }

    std::cout << "文件信息: " << filename << std::endl;
    std::cout << "----------------------------------------" << std::endl;
    std::cout << "INode索引: " << inodeIndex << std::endl;
    std::cout << "文件大小: " << inode->size << " 字节" << std::endl;
    std::cout << "占用块数: " << inode->blocks << std::endl;

    // 显示直接块
    std::cout << "直接块: ";
    bool hasDirectBlocks = false;
    for (uint32_t i = 0; i < 12; i++) {
        if (inode->direct[i] != 0) {
            if (hasDirectBlocks) std::cout << ", ";
            std::cout << inode->direct[i];
            hasDirectBlocks = true;
        }
    }
    if (!hasDirectBlocks) std::cout << "无";
    std::cout << std::endl;

    // 显示间接块信息
    if (inode->indirect != 0) {
        std::cout << "一级间接块: " << inode->indirect << std::endl;
    }
    if (inode->doubleIndirect != 0) {
        std::cout << "二级间接块: " << inode->doubleIndirect << std::endl;
    }
    if (inode->tripleIndirect != 0) {
        std::cout << "三级间接块: " << inode->tripleIndirect << std::endl;
    }
    std::cout << "----------------------------------------" << std::endl;

    delete inode;
    return 0;
}

int FileSystem::diskInfo()
{
    // if (!mounted) {
    //     std::cerr << "文件系统未挂载" << std::endl;
    //     return -1;
    // }

    std::cout << "磁盘空间信息:" << std::endl;
    std::cout << "----------------------------------------" << std::endl;
    std::cout << "总块数: " << fsSuperBlock->totalBlocks << std::endl;
    std::cout << "空闲块数: " << fsSuperBlock->freeBlocks << std::endl;
    std::cout << "已用块数: " << (fsSuperBlock->totalBlocks - fsSuperBlock->freeBlocks) << std::endl;
    std::cout << "总INode数: " << fsSuperBlock->totalInodes << std::endl;
    std::cout << "空闲INode数: " << fsSuperBlock->freeInodes << std::endl;
    std::cout << "已用INode数: " << (fsSuperBlock->totalInodes - fsSuperBlock->freeInodes) << std::endl;
    std::cout << "块大小: " << fsSuperBlock->blockSize << " 字节" << std::endl;
    std::cout << "总容量: " << (fsSuperBlock->totalBlocks * fsSuperBlock->blockSize / 1024 / 1024) << " MB" << std::endl;
    std::cout << "已用容量: " << ((fsSuperBlock->totalBlocks - fsSuperBlock->freeBlocks) * fsSuperBlock->blockSize / 1024 / 1024) << " MB" << std::endl;
    std::cout << "空闲容量: " << (fsSuperBlock->freeBlocks * fsSuperBlock->blockSize / 1024 / 1024) << " MB" << std::endl;
    std::cout << "----------------------------------------" << std::endl;

    return 0;
}

// ========== 内部辅助函数 ==========

int FileSystem::findFileINode(const std::string& filename)
{
    // 遍历所有INode查找文件
    for (uint32_t i = 0; i < fsSuperBlock->totalInodes; i++) {
        // 检查INode是否被使用
        if (inodeBitMap->getBit(i) == 1) {
            INode* inode = new INode();
            if (BlockOperate::INodeRead(fd, inode, i) == -1) {
                delete inode;
                continue;
            }

            if (strcmp(inode->fileName, filename.c_str()) == 0) {
                delete inode;
                return i;
            }

            delete inode;
        }
    }

    return -1;  // 未找到
}

int FileSystem::allocateINode()
{
    int index = inodeBitMap->findFirstFreeBit();
    if (index == -1) {
        return -1;
    }

    inodeBitMap->setBit(index);
    BlockOperate::INodeBitMapWrite(fd, inodeBitMap);

    // 更新超级块
    fsSuperBlock->freeInodes--;
    BlockOperate::SuperBlockWrite(fd);

    return index;
}

int FileSystem::allocateBlock()
{
    int index = blockBitMap->findFirstFreeBit();
    if (index == -1) {
        return -1;
    }

    blockBitMap->setBit(index);
    BlockOperate::BlockBitMapWrite(fd, blockBitMap);

    // 更新超级块
    fsSuperBlock->freeBlocks--;
    BlockOperate::SuperBlockWrite(fd);

    return index;
}

void FileSystem::freeINode(int inodeIndex)
{
    inodeBitMap->clearBit(inodeIndex);
    BlockOperate::INodeBitMapWrite(fd, inodeBitMap);

    //更新超级块
    fsSuperBlock->freeInodes++;
    BlockOperate::SuperBlockWrite(fd);
}

void FileSystem::freeBlock(int blockIndex)
{
    blockBitMap->clearBit(blockIndex);
    BlockOperate::BlockBitMapWrite(fd, blockBitMap);

    // 更新超级块
    fsSuperBlock->freeBlocks++;
    BlockOperate::SuperBlockWrite(fd);
}

// ========== 间接块辅助函数 ==========

// 获取逻辑块号对应的物理块号
// logicalBlock: 文件中的逻辑块号 (0, 1, 2, ...)
// 返回: 物理块号，如果未分配则返回0
int FileSystem::getBlockNumber(const INode* inode, uint32_t logicalBlock)
{
    const uint32_t PTRS_PER_BLOCK = fsSuperBlock->blockSize / sizeof(uint32_t);  // 每个块能存储的指针数 (4096/4=1024)
    const uint32_t DIRECT_BLOCKS = 12;
    const uint32_t INDIRECT_BLOCKS = PTRS_PER_BLOCK;  // 1024
    const uint32_t DOUBLE_INDIRECT_BLOCKS = PTRS_PER_BLOCK * PTRS_PER_BLOCK;  // 1024*1024
    const uint32_t TRIPLE_INDIRECT_BLOCKS = PTRS_PER_BLOCK * PTRS_PER_BLOCK * PTRS_PER_BLOCK;  // 1024*1024*1024

    // 1. 直接块 (0-11): 12个块
    if (logicalBlock < DIRECT_BLOCKS) {
        return inode->direct[logicalBlock];
    }
    logicalBlock -= DIRECT_BLOCKS;

    // 2. 一级间接块 (12 - 1035): 1024个块
    if (logicalBlock < INDIRECT_BLOCKS) {
        if (inode->indirect == 0) return 0;

        // 读取间接块
        uint32_t indirectBlock[PTRS_PER_BLOCK];
        if (BlockOperate::DataBlockRead(fd, indirectBlock, inode->indirect) == -1) {
            return 0;
        }
        return indirectBlock[logicalBlock];
    }
    logicalBlock -= INDIRECT_BLOCKS;

    // 3. 二级间接块 (1036 - 1049611): 1024*1024个块
    if (logicalBlock < DOUBLE_INDIRECT_BLOCKS) {
        if (inode->doubleIndirect == 0) return 0;

        // 读取二级间接块
        uint32_t doubleIndirectBlock[PTRS_PER_BLOCK];
        if (BlockOperate::DataBlockRead(fd, doubleIndirectBlock, inode->doubleIndirect) == -1) {
            return 0;
        }

        uint32_t firstLevelIndex = logicalBlock / PTRS_PER_BLOCK;
        uint32_t secondLevelIndex = logicalBlock % PTRS_PER_BLOCK;

        if (doubleIndirectBlock[firstLevelIndex] == 0) return 0;

        // 读取一级间接块
        uint32_t indirectBlock[PTRS_PER_BLOCK];
        if (BlockOperate::DataBlockRead(fd, indirectBlock, doubleIndirectBlock[firstLevelIndex]) == -1) {
            return 0;
        }
        return indirectBlock[secondLevelIndex];
    }
    logicalBlock -= DOUBLE_INDIRECT_BLOCKS;

    // 4. 三级间接块 (1049612 - 1074790411): 1024*1024*1024个块
    if (logicalBlock < TRIPLE_INDIRECT_BLOCKS) {
        if (inode->tripleIndirect == 0) return 0;

        // 读取三级间接块
        uint32_t tripleIndirectBlock[PTRS_PER_BLOCK];
        if (BlockOperate::DataBlockRead(fd, tripleIndirectBlock, inode->tripleIndirect) == -1) {
            return 0;
        }

        uint32_t firstLevelIndex = logicalBlock / (PTRS_PER_BLOCK * PTRS_PER_BLOCK);
        uint32_t secondLevelIndex = (logicalBlock / PTRS_PER_BLOCK) % PTRS_PER_BLOCK;
        uint32_t thirdLevelIndex = logicalBlock % PTRS_PER_BLOCK;

        if (tripleIndirectBlock[firstLevelIndex] == 0) return 0;

        // 读取二级间接块
        uint32_t doubleIndirectBlock[PTRS_PER_BLOCK];
        if (BlockOperate::DataBlockRead(fd, doubleIndirectBlock, tripleIndirectBlock[firstLevelIndex]) == -1) {
            return 0;
        }

        if (doubleIndirectBlock[secondLevelIndex] == 0) return 0;

        // 读取一级间接块
        uint32_t indirectBlock[PTRS_PER_BLOCK];
        if (BlockOperate::DataBlockRead(fd, indirectBlock, doubleIndirectBlock[secondLevelIndex]) == -1) {
            return 0;
        }
        return indirectBlock[thirdLevelIndex];
    }

    // 超出最大文件大小
    return 0;
}

// 为文件分配指定逻辑块的物理块
// 如果需要，会自动分配间接块
int FileSystem::allocateBlockForFile(INode* inode, uint32_t logicalBlock)
{
    const uint32_t PTRS_PER_BLOCK = fsSuperBlock->blockSize / sizeof(uint32_t);
    const uint32_t DIRECT_BLOCKS = 12;
    const uint32_t INDIRECT_BLOCKS = PTRS_PER_BLOCK;
    const uint32_t DOUBLE_INDIRECT_BLOCKS = PTRS_PER_BLOCK * PTRS_PER_BLOCK;
    const uint32_t TRIPLE_INDIRECT_BLOCKS = PTRS_PER_BLOCK * PTRS_PER_BLOCK * PTRS_PER_BLOCK;

    // 1. 直接块
    if (logicalBlock < DIRECT_BLOCKS) {
        if (inode->direct[logicalBlock] == 0) {
            int blockNum = allocateBlock();
            if (blockNum == -1) return -1;
            inode->direct[logicalBlock] = blockNum;
        }
        return inode->direct[logicalBlock];
    }
    logicalBlock -= DIRECT_BLOCKS;

    // 2. 一级间接块
    if (logicalBlock < INDIRECT_BLOCKS) {
        // 分配间接块（如果还没有）
        if (inode->indirect == 0) {
            int blockNum = allocateBlock();
            if (blockNum == -1) return -1;
            inode->indirect = blockNum;

            // 初始化间接块（全部清零）
            uint32_t zeroBlock[PTRS_PER_BLOCK];
            memset(zeroBlock, 0, fsSuperBlock->blockSize);
            BlockOperate::DataBlockWrite(fd, zeroBlock, inode->indirect);
        }

        // 读取间接块
        uint32_t indirectBlock[PTRS_PER_BLOCK];
        BlockOperate::DataBlockRead(fd, indirectBlock, inode->indirect);

        // 分配数据块（如果还没有）
        if (indirectBlock[logicalBlock] == 0) {
            int blockNum = allocateBlock();
            if (blockNum == -1) return -1;
            indirectBlock[logicalBlock] = blockNum;

            // 写回间接块
            BlockOperate::DataBlockWrite(fd, indirectBlock, inode->indirect);
        }
        return indirectBlock[logicalBlock];
    }
    logicalBlock -= INDIRECT_BLOCKS;

    // 3. 二级间接块
    if (logicalBlock < DOUBLE_INDIRECT_BLOCKS) {
        // 分配二级间接块（如果还没有）
        if (inode->doubleIndirect == 0) {
            int blockNum = allocateBlock();
            if (blockNum == -1) return -1;
            inode->doubleIndirect = blockNum;

            uint32_t zeroBlock[PTRS_PER_BLOCK];
            memset(zeroBlock, 0, fsSuperBlock->blockSize);
            BlockOperate::DataBlockWrite(fd, zeroBlock, inode->doubleIndirect);
        }

        uint32_t firstLevelIndex = logicalBlock / PTRS_PER_BLOCK;
        uint32_t secondLevelIndex = logicalBlock % PTRS_PER_BLOCK;

        // 读取二级间接块
        uint32_t doubleIndirectBlock[PTRS_PER_BLOCK];
        BlockOperate::DataBlockRead(fd, doubleIndirectBlock, inode->doubleIndirect);

        // 分配一级间接块（如果还没有）
        if (doubleIndirectBlock[firstLevelIndex] == 0) {
            int blockNum = allocateBlock();
            if (blockNum == -1) return -1;
            doubleIndirectBlock[firstLevelIndex] = blockNum;

            uint32_t zeroBlock[PTRS_PER_BLOCK];
            memset(zeroBlock, 0, fsSuperBlock->blockSize);
            BlockOperate::DataBlockWrite(fd, zeroBlock, blockNum);

            // 写回二级间接块
            BlockOperate::DataBlockWrite(fd, doubleIndirectBlock, inode->doubleIndirect);
        }

        // 读取一级间接块
        uint32_t indirectBlock[PTRS_PER_BLOCK];
        BlockOperate::DataBlockRead(fd, indirectBlock, doubleIndirectBlock[firstLevelIndex]);

        // 分配数据块（如果还没有）
        if (indirectBlock[secondLevelIndex] == 0) {
            int blockNum = allocateBlock();
            if (blockNum == -1) return -1;
            indirectBlock[secondLevelIndex] = blockNum;

            // 写回一级间接块
            BlockOperate::DataBlockWrite(fd, indirectBlock, doubleIndirectBlock[firstLevelIndex]);
        }
        return indirectBlock[secondLevelIndex];
    }
    logicalBlock -= DOUBLE_INDIRECT_BLOCKS;

    // 4. 三级间接块
    if (logicalBlock < TRIPLE_INDIRECT_BLOCKS) {
        // 分配三级间接块（如果还没有）
        if (inode->tripleIndirect == 0) {
            int blockNum = allocateBlock();
            if (blockNum == -1) return -1;
            inode->tripleIndirect = blockNum;

            uint32_t zeroBlock[PTRS_PER_BLOCK];
            memset(zeroBlock, 0, fsSuperBlock->blockSize);
            BlockOperate::DataBlockWrite(fd, zeroBlock, inode->tripleIndirect);
        }

        uint32_t firstLevelIndex = logicalBlock / (PTRS_PER_BLOCK * PTRS_PER_BLOCK);
        uint32_t secondLevelIndex = (logicalBlock / PTRS_PER_BLOCK) % PTRS_PER_BLOCK;
        uint32_t thirdLevelIndex = logicalBlock % PTRS_PER_BLOCK;

        // 读取三级间接块
        uint32_t tripleIndirectBlock[PTRS_PER_BLOCK];
        BlockOperate::DataBlockRead(fd, tripleIndirectBlock, inode->tripleIndirect);

        // 分配二级间接块（如果还没有）
        if (tripleIndirectBlock[firstLevelIndex] == 0) {
            int blockNum = allocateBlock();
            if (blockNum == -1) return -1;
            tripleIndirectBlock[firstLevelIndex] = blockNum;

            uint32_t zeroBlock[PTRS_PER_BLOCK];
            memset(zeroBlock, 0, fsSuperBlock->blockSize);
            BlockOperate::DataBlockWrite(fd, zeroBlock, blockNum);

            // 写回三级间接块
            BlockOperate::DataBlockWrite(fd, tripleIndirectBlock, inode->tripleIndirect);
        }

        // 读取二级间接块
        uint32_t doubleIndirectBlock[PTRS_PER_BLOCK];
        BlockOperate::DataBlockRead(fd, doubleIndirectBlock, tripleIndirectBlock[firstLevelIndex]);

        // 分配一级间接块（如果还没有）
        if (doubleIndirectBlock[secondLevelIndex] == 0) {
            int blockNum = allocateBlock();
            if (blockNum == -1) return -1;
            doubleIndirectBlock[secondLevelIndex] = blockNum;

            uint32_t zeroBlock[PTRS_PER_BLOCK];
            memset(zeroBlock, 0, fsSuperBlock->blockSize);
            BlockOperate::DataBlockWrite(fd, zeroBlock, blockNum);

            // 写回二级间接块
            BlockOperate::DataBlockWrite(fd, doubleIndirectBlock, tripleIndirectBlock[firstLevelIndex]);
        }

        // 读取一级间接块
        uint32_t indirectBlock[PTRS_PER_BLOCK];
        BlockOperate::DataBlockRead(fd, indirectBlock, doubleIndirectBlock[secondLevelIndex]);

        // 分配数据块（如果还没有）
        if (indirectBlock[thirdLevelIndex] == 0) {
            int blockNum = allocateBlock();
            if (blockNum == -1) return -1;
            indirectBlock[thirdLevelIndex] = blockNum;

            // 写回一级间接块
            BlockOperate::DataBlockWrite(fd, indirectBlock, doubleIndirectBlock[secondLevelIndex]);
        }
        return indirectBlock[thirdLevelIndex];
    }

    // 超出最大文件大小
    std::cerr << "文件太大，超出支持的最大大小" << std::endl;
    return -1;
}

// 递归释放间接块
// blockNum: 要释放的块号
// level: 0=直接数据块, 1=一级间接块, 2=二级间接块, 3=三级间接块
void FileSystem::freeIndirectBlocks(uint32_t blockNum, int level)
{
    if (blockNum == 0) return;

    if (level > 0) {
        // 读取间接块
        const uint32_t PTRS_PER_BLOCK = fsSuperBlock->blockSize / sizeof(uint32_t);
        uint32_t indirectBlock[PTRS_PER_BLOCK];
        if (BlockOperate::DataBlockRead(fd, indirectBlock, blockNum) == -1) {
            return;
        }

        // 递归释放所有指向的块
        for (uint32_t i = 0; i < PTRS_PER_BLOCK; i++) {
            if (indirectBlock[i] != 0) {
                freeIndirectBlocks(indirectBlock[i], level - 1);
            }
        }
    }

    // 释放当前块
    freeBlock(blockNum);
}

int FileSystem::renameFile(const std::string& oldName, const std::string& newName)
{
    if (!mounted) {
        std::cerr << "文件系统未挂载" << std::endl;
        return -1;
    }

    // 检查新文件名长度
    if (newName.length() >= 32) {
        std::cerr << "文件名过长（最大31字符）" << std::endl;
        return -1;
    }

    // 检查新文件名是否已存在
    if (findFileINode(newName) != -1) {
        std::cerr << "目标文件名已存在: " << newName << std::endl;
        return -1;
    }

    // 查找原文件
    int inodeIndex = findFileINode(oldName);
    if (inodeIndex == -1) {
        std::cerr << "文件不存在: " << oldName << std::endl;
        return -1;
    }

    // 读取INode
    INode* inode = new INode();
    if (BlockOperate::INodeRead(fd, inode, inodeIndex) == -1) {
        std::cerr << "读取INode失败" << std::endl;
        delete inode;
        return -1;
    }

    // 修改文件名
    strncpy(inode->fileName, newName.c_str(), 31);
    inode->fileName[31] = '\0';

    // 写回INode
    if (BlockOperate::INodeWrite(fd, inode, inodeIndex) == -1) {
        std::cerr << "写入INode失败" << std::endl;
        delete inode;
        return -1;
    }

    delete inode;

    std::cout << "文件重命名成功: " << oldName << " -> " << newName << std::endl;
    return 0;
}
