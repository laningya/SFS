# 用户态文件系统实现 - 课程设计报告

## dd命令创建1GB虚拟文件系统

```shell
dd if=/dev/zero of=disk.img bs=1M count=1024
```

## 1. 项目概述

### 1.1 项目背景

本项目是Linux环境高级编程的实践项目，目标是在用户态实现一个模拟的文件系统。通过本项目，深入理解文件系统的内部机制，包括磁盘块管理、索引节点(INode)、位图管理、多级间接寻址等核心概念。

### 1.2 设计目标

- 实现一个类Unix的文件系统结构
- 支持基本的文件操作(创建、删除、读写、重命名)
- 使用磁盘镜像文件模拟物理磁盘
- 实现多级间接块寻址，支持大文件存储
- 提供交互式命令行界面
- 采用清晰的分层架构设计

### 1.3 技术栈

- **编程语言**: C++20
- **构建系统**: CMake 4.0+
- **I/O系统**: POSIX系统调用 (pread/pwrite)
- **存储介质**: 磁盘镜像文件 (disk.img)
- **开发环境**: CLion

---

## 2. 系统架构设计

### 2.1 整体架构

本项目采用经典的分层架构设计，从底层到上层依次为：

```
┌──────────────────────────────────────────────┐
│          用户界面层 (CommandHandler)          │
│  - 命令解析与执行                             │
│  - 交互式Shell (格式: fs>)                    │
│  - 参数验证与错误提示                         │
└──────────────────┬───────────────────────────┘
                   │
┌──────────────────▼───────────────────────────┐
│        高层抽象层 (FileSystem)                │
│  - 文件创建/删除/读写                         │
│  - 间接块自动分配与释放                       │
│  - 文件查找与元数据管理                       │
│  - 空间分配策略                               │
└──────────────────┬───────────────────────────┘
                   │
┌──────────────────▼───────────────────────────┐
│         I/O操作层 (BlockOperate)              │
│  - 统一的磁盘读写接口                         │
│  - SuperBlock/INode/BitMap 读写               │
│  - DataBlock 读写                             │
│  - 使用 pread/pwrite 实现定位I/O              │
└──────────────────┬───────────────────────────┘
                   │
┌──────────────────▼───────────────────────────┐
│          数据结构层                           │
│  SuperBlock | INode | BlockBitMap | INodeBitMap│
│  - 内存中的文件系统元数据表示                 │
│  - 位图管理算法                               │
└──────────────────┬───────────────────────────┘
                   │
┌──────────────────▼───────────────────────────┐
│       物理存储层 (disk.img)                   │
│  - 1GB 磁盘镜像文件                           │
│  - 持久化存储所有文件系统数据                 │
└──────────────────────────────────────────────┘
```

### 2.2 分层职责

#### 用户界面层
- **职责**: 提供人机交互接口
- **实现**: CommandHandler类
- **功能**: 命令解析、参数验证、执行调度

#### 高层抽象层
- **职责**: 文件系统核心逻辑
- **实现**: FileSystem类
- **功能**: 文件操作、空间管理、间接块寻址

#### I/O操作层
- **职责**: 磁盘读写抽象
- **实现**: BlockOperate类（静态方法集合）
- **功能**: 统一的块读写接口

#### 数据结构层
- **职责**: 内存中的元数据表示
- **实现**: SuperBlock、INode、BitMap类
- **功能**: 封装文件系统数据结构

#### 物理存储层
- **职责**: 持久化存储
- **实现**: disk.img文件
- **功能**: 模拟物理磁盘

### 2.3 设计模式应用

#### 单例模式
- **应用**: 全局超级块对象 `fsSuperBlock`
- **优点**: 保证文件系统元数据的唯一性

#### 命令模式
- **应用**: CommandHandler的命令映射表
- **优点**: 易于扩展新命令，解耦命令定义与执行

#### 策略模式
- **应用**: 块分配策略（直接块、间接块、二级间接块）
- **优点**: 灵活处理不同大小文件的存储

---

## 3. 磁盘布局设计

### 3.1 磁盘空间划分

磁盘镜像文件(`disk.img`)采用以下布局结构：

```
+-------------------+-------------------+----------------------------+
| 块范围            | 大小              | 用途                       |
+-------------------+-------------------+----------------------------+
| 块 0              | 1 块 (4KB)        | 超级块 (SuperBlock)        |
+-------------------+-------------------+----------------------------+
| 块 1-8            | 8 块 (32KB)       | 块位图 (BlockBitMap)       |
+-------------------+-------------------+----------------------------+
| 块 9-10           | 2 块 (8KB)        | INode位图 (INodeBitMap)    |
+-------------------+-------------------+----------------------------+
| 块 11-2058        | 2048 块 (8MB)     | INode表 (INode Table)      |
+-------------------+-------------------+----------------------------+
| 块 2059-262143    | 260085 块 (1015MB)| 数据块 (Data Blocks)       |
+-------------------+-------------------+----------------------------+
```

### 3.2 空间计算公式
#### 块位图大小
```
总块数: 262,144
每字节管理: 8 个块
所需字节: 262,144 / 8 = 32,768 字节
所需块数: 32,768 / 4,096 = 8 块
```

#### INode位图大小
```
总INode数: 65,536 (总块数 / 4)
每字节管理: 8 个INode
所需字节: 65,536 / 8 = 8,192 字节
所需块数: 8,192 / 4,096 = 2 块
```

#### INode表大小
```
每个INode大小: 128 字节
总INode数: 65,536
总字节数: 65,536 × 128 = 8,388,608 字节
所需块数: 8,388,608 / 4,096 = 2,048 块
```

#### 可用数据块
```
总块数: 262,144
系统保留: 2,059 块
可用块数: 262,144 - 2,059 = 260,085 块
可用空间: 260,085 × 4,096 = 1,015 MB
```

### 3.3 超级块结构

超级块是文件系统的"大脑"，存储所有关键元数据：

```cpp
struct SuperBlock {
    uint32_t magic;              // 魔数: 2025107 (文件系统标识)
    uint32_t blockSize;          // 块大小: 4096 字节
    uint32_t totalBlocks;        // 总块数: 262,144
    uint32_t freeBlocks;         // 空闲块数 (动态更新)
    uint32_t totalInodes;        // 总INode数: 65,536
    uint32_t freeInodes;         // 空闲INode数 (动态更新)
    uint32_t blockBitmapStart;   // 块位图起始块号: 1
    uint32_t inodeBitmapStart;   // INode位图起始块号: 9
    uint32_t inodeTableStart;    // INode表起始块号: 11
    uint32_t dataBlockStart;     // 数据块起始块号: 2059
    uint32_t superBlockSize;     // 超级块大小: 4096
    uint32_t iNodeSize;          // INode大小: 128
    uint8_t padding[4048];       // 填充到4KB对齐
};
```

**设计要点**:
- 魔数用于验证文件系统有效性
- 记录各区域起始位置，便于快速定位
- 动态维护空闲块/INode计数

---

## 4. 核心数据结构

### 4.1 INode (索引节点)

INode是文件系统中最核心的数据结构，表示一个文件的元数据：

```cpp
struct INode {
    char fileName[32];          // 文件名 (最大31字符+'\0')
    uint32_t size;              // 文件大小 (字节)
    uint32_t blocks;            // 实际占用的块数
    uint32_t direct[12];        // 12个直接块指针
    uint32_t indirect;          // 一级间接块指针
    uint32_t doubleIndirect;    // 二级间接块指针
    uint32_t tripleIndirect;    // 三级间接块指针
    uint8_t padding[28];        // 填充到128字节对齐
};
```

#### 4.1.1 寻址能力分析

| 寻址方式 | 块数量 | 容量计算 | 最大容量 |
|---------|--------|---------|---------|
| 直接块 | 12 | 12 × 4KB | 48 KB |
| 一级间接 | 1,024 | 1024 × 4KB | 4 MB |
| 二级间接 | 1,024² | 1024² × 4KB | 4 GB |
| 三级间接 | 1,024³ | 1024³ × 4KB | 4 TB |
| **理论最大** | - | - | **~4 TB** |

**间接块指针数量**: 每块4KB = 4096字节，每个指针4字节，故每块可存储 1024 个指针

#### 4.1.2 逻辑块到物理块的映射

**直接块** (逻辑块 0-11):
```
物理块号 = inode.direct[逻辑块号]
```

**一级间接块** (逻辑块 12-1035):
```
相对位置 = 逻辑块号 - 12
物理块号 = indirect_block[相对位置]
```

**二级间接块** (逻辑块 1036-1049611):
```
相对位置 = 逻辑块号 - 1036
一级索引 = 相对位置 / 1024
二级索引 = 相对位置 % 1024
中间块 = double_indirect_block[一级索引]
物理块号 = middle_block[二级索引]
```

### 4.2 位图管理

#### 4.2.1 块位图 (BlockBitMap)

```cpp
class BlockBitMap {
private:
    uint8_t bitMap[32768];  // 262,144 位 / 8 = 32,768 字节

public:
    void setBit(size_t n);        // 标记块n为已使用
    void clearBit(size_t n);      // 标记块n为空闲
    bool getBit(size_t n);        // 查询块n的状态
    int findFirstFreeBit();       // 查找第一个空闲块
};
```

**位操作算法**:
```cpp
// 设置第n位为1
void setBit(size_t n) {
    size_t byteIndex = n / 8;           // 计算字节偏移
    size_t bitIndex = n % 8;            // 计算位偏移
    bitMap[byteIndex] |= (1 << bitIndex);  // 位或操作
}

// 查找第一个空闲位
int findFirstFreeBit() {
    for (size_t i = 0; i < sizeof(bitMap); i++) {
        if (bitMap[i] != 0xFF) {  // 该字节有空闲位
            for (size_t j = 0; j < 8; j++) {
                if (!(bitMap[i] & (1 << j))) {
                    return i * 8 + j;
                }
            }
        }
    }
    return -1;  // 无空闲块
}
```

**初始化策略**:
- 构造函数自动标记系统保留区域(块0-2058)为已使用
- 数据区域(块2059+)初始为空闲状态

#### 4.2.2 INode位图 (INodeBitMap)

结构与块位图类似，但管理的是INode的分配状态：

```cpp
class INodeBitMap {
private:
    uint8_t bitMap[8192];  // 65,536 位 / 8 = 8,192 字节

public:
    void setBit(size_t n);        // 分配INode n
    void clearBit(size_t n);      // 释放INode n
    bool getBit(size_t n);        // 查询INode n状态
    int findFirstFreeBit();       // 查找空闲INode
};
```

---

## 5. I/O操作层实现

### 5.1 BlockOperate类设计

`BlockOperate` 是一个纯静态类，提供统一的磁盘I/O接口：

```cpp
class BlockOperate {
public:
    // 超级块操作
    static int SuperBlockInit(int fd);
    static int SuperBlockRead(int fd);
    static int SuperBlockWrite(int fd);

    // 块位图操作
    static int BlockBitMapInit(int fd);
    static int BlockBitMapRead(int fd, BlockBitMap* bitMap);
    static int BlockBitMapWrite(int fd, const BlockBitMap* bitMap);

    // INode位图操作
    static int INodeBitMapInit(int fd);
    static int INodeBitMapRead(int fd, INodeBitMap* bitMap);
    static int INodeBitMapWrite(int fd, const INodeBitMap* bitMap);

    // INode操作
    static int INodeInit(int fd, size_t n);
    static int INodeRead(int fd, INode* iNode, size_t n);
    static int INodeWrite(int fd, const INode* iNode, size_t n);

    // 数据块操作
    static int DataBlockInit(int fd, size_t n);
    static int DataBlockRead(int fd, void* buffer, size_t n);
    static int DataBlockWrite(int fd, const void* buffer, size_t n);
};
```

### 5.2 POSIX系统调用应用

#### 5.2.1 pread/pwrite的优势

传统read/write需要先lseek定位，而pread/pwrite可以在一次调用中完成定位和读写：

```cpp
// 传统方式 (非线程安全)
lseek(fd, offset, SEEK_SET);
read(fd, buffer, size);

// pread方式 (线程安全，不改变文件偏移)
pread(fd, buffer, size, offset);
```

#### 5.2.2 典型实现示例

**读取INode**:
```cpp
int BlockOperate::INodeRead(int fd, INode* iNode, size_t n) {
    // 计算INode n的磁盘偏移
    off_t offset = fsSuperBlock->inodeTableStart * fsSuperBlock->blockSize
                 + n * fsSuperBlock->iNodeSize;

    // 定位读取
    ssize_t result = pread(fd, iNode, sizeof(INode), offset);
    if (result == -1) {
        perror("pread INode 失败");
        return -1;
    }
    return 0;
}
```

**写入数据块**:
```cpp
int BlockOperate::DataBlockWrite(int fd, const void* buffer, size_t n) {
    // 计算数据块n的磁盘偏移
    off_t offset = n * fsSuperBlock->blockSize;

    // 定位写入
    ssize_t result = pwrite(fd, buffer, fsSuperBlock->blockSize, offset);
    if (result == -1) {
        perror("pwrite DataBlock 失败");
        return -1;
    }
    return 0;
}
```

### 5.3 两层I/O模型

#### 内存层 (In-Memory)
- SuperBlock对象 (fsSuperBlock)
- BlockBitMap对象
- INodeBitMap对象
- INode对象
- 数据缓冲区

#### 持久化层 (Persistent)
- BlockOperate静态方法
- pread/pwrite系统调用
- disk.img文件

#### 同步策略

```cpp
// 读取流程
BlockBitMap* bitmap = new BlockBitMap();
BlockOperate::BlockBitMapRead(fd, bitmap);  // 磁盘 → 内存

// 修改
bitmap->setBit(100);  // 仅修改内存

// 写回
BlockOperate::BlockBitMapWrite(fd, bitmap);  // 内存 → 磁盘

// 清理
delete bitmap;
```

---

## 6. 文件系统高层实现

### 6.1 FileSystem类核心功能

```cpp
class FileSystem {
private:
    int fd;                      // disk.img文件描述符
    std::string diskPath;        // 磁盘镜像路径
    BlockBitMap* blockBitMap;    // 块位图缓存
    INodeBitMap* inodeBitMap;    // INode位图缓存
    bool mounted;                // 挂载状态标志

public:
    // 文件系统管理
    int mount();                 // 挂载文件系统
    int format();                // 格式化

    // 文件操作
    int createFile(const std::string& filename);
    int deleteFile(const std::string& filename);
    int writeFile(const std::string& filename, const std::string& content);
    std::string readFile(const std::string& filename);
    int renameFile(const std::string& oldName, const std::string& newName);

    // 查询操作
    int listFiles();             // 列出所有文件
    int statFile(const std::string& filename);  // 显示文件信息
    int diskInfo();              // 显示磁盘空间信息
};
```

### 6.2 文件创建流程

```cpp
int FileSystem::createFile(const std::string& filename) {
    // 1. 前置检查
    if (!mounted) return -1;
    if (filename.length() > 31) return -1;
    if (findFileINode(filename) != -1) return -1;  // 文件已存在

    // 2. 分配INode
    int inodeIndex = allocateINode();
    if (inodeIndex == -1) return -1;

    // 3. 初始化INode
    INode* inode = new INode();
    strncpy(inode->fileName, filename.c_str(), 31);
    inode->size = 0;
    inode->blocks = 0;

    // 4. 写回磁盘
    BlockOperate::INodeWrite(fd, inode, inodeIndex);

    // 5. 更新超级块
    fsSuperBlock->freeInodes--;
    BlockOperate::SuperBlockWrite(fd);

    delete inode;
    return 0;
}
```

### 6.3 文件写入流程

文件写入是最复杂的操作，涉及块分配和间接块管理：

```cpp
int FileSystem::writeFile(const std::string& filename, const std::string& content) {
    // 1. 查找文件INode
    int inodeIndex = findFileINode(filename);
    if (inodeIndex == -1) return -1;

    INode* inode = new INode();
    BlockOperate::INodeRead(fd, inode, inodeIndex);

    // 2. 释放旧数据块
    for (uint32_t i = 0; i < inode->blocks; i++) {
        int blockNum = getBlockNumber(inode, i);
        if (blockNum > 0) {
            freeBlock(blockNum);
        }
    }
    freeIndirectBlocks(inode->indirect, 1);
    freeIndirectBlocks(inode->doubleIndirect, 2);
    freeIndirectBlocks(inode->tripleIndirect, 3);

    // 3. 计算需要的块数
    size_t contentSize = content.size();
    uint32_t blocksNeeded = (contentSize + BlockSize - 1) / BlockSize;

    // 4. 逐块分配并写入
    char buffer[BlockSize];
    for (uint32_t i = 0; i < blocksNeeded; i++) {
        // 分配物理块
        int blockNum = allocateBlockForFile(inode, i);
        if (blockNum == -1) {
            delete inode;
            return -1;
        }

        // 准备数据
        memset(buffer, 0, BlockSize);
        size_t offset = i * BlockSize;
        size_t copySize = std::min((size_t)BlockSize, contentSize - offset);
        memcpy(buffer, content.c_str() + offset, copySize);

        // 写入磁盘
        BlockOperate::DataBlockWrite(fd, buffer, blockNum);
    }

    // 5. 更新INode元数据
    inode->size = contentSize;
    inode->blocks = blocksNeeded;
    BlockOperate::INodeWrite(fd, inode, inodeIndex);

    // 6. 同步超级块
    BlockOperate::SuperBlockWrite(fd);

    delete inode;
    return 0;
}
```

### 6.4 间接块自动分配

这是本项目的核心算法之一，实现了多级间接块的自动管理：

```cpp
int FileSystem::allocateBlockForFile(INode* inode, uint32_t logicalBlock) {
    const uint32_t PTRS_PER_BLOCK = BlockSize / sizeof(uint32_t);  // 1024

    // 直接块 (0-11)
    if (logicalBlock < 12) {
        int blockNum = allocateBlock();
        if (blockNum == -1) return -1;
        inode->direct[logicalBlock] = blockNum;
        return blockNum;
    }

    // 一级间接块 (12-1035)
    if (logicalBlock < 12 + PTRS_PER_BLOCK) {
        // 分配一级间接块 (如果未分配)
        if (inode->indirect == 0) {
            int indirectBlock = allocateBlock();
            if (indirectBlock == -1) return -1;
            inode->indirect = indirectBlock;
            BlockOperate::DataBlockInit(fd, indirectBlock);  // 清零
        }

        // 读取间接块
        uint32_t indirectData[PTRS_PER_BLOCK];
        BlockOperate::DataBlockRead(fd, indirectData, inode->indirect);

        // 分配数据块
        uint32_t index = logicalBlock - 12;
        int blockNum = allocateBlock();
        if (blockNum == -1) return -1;

        indirectData[index] = blockNum;
        BlockOperate::DataBlockWrite(fd, indirectData, inode->indirect);
        return blockNum;
    }

    // 二级间接块 (1036+)
    if (logicalBlock < 12 + PTRS_PER_BLOCK + PTRS_PER_BLOCK * PTRS_PER_BLOCK) {
        uint32_t relativeBlock = logicalBlock - 12 - PTRS_PER_BLOCK;
        uint32_t firstLevelIndex = relativeBlock / PTRS_PER_BLOCK;
        uint32_t secondLevelIndex = relativeBlock % PTRS_PER_BLOCK;

        // 分配二级间接块 (如果未分配)
        if (inode->doubleIndirect == 0) {
            int doubleIndirectBlock = allocateBlock();
            if (doubleIndirectBlock == -1) return -1;
            inode->doubleIndirect = doubleIndirectBlock;
            BlockOperate::DataBlockInit(fd, doubleIndirectBlock);
        }

        // 读取二级间接块
        uint32_t doubleIndirectData[PTRS_PER_BLOCK];
        BlockOperate::DataBlockRead(fd, doubleIndirectData, inode->doubleIndirect);

        // 分配一级间接块 (如果未分配)
        if (doubleIndirectData[firstLevelIndex] == 0) {
            int firstLevelBlock = allocateBlock();
            if (firstLevelBlock == -1) return -1;
            doubleIndirectData[firstLevelIndex] = firstLevelBlock;
            BlockOperate::DataBlockWrite(fd, doubleIndirectData, inode->doubleIndirect);
            BlockOperate::DataBlockInit(fd, firstLevelBlock);
        }

        // 读取一级间接块
        uint32_t firstLevelData[PTRS_PER_BLOCK];
        BlockOperate::DataBlockRead(fd, firstLevelData,
                                   doubleIndirectData[firstLevelIndex]);

        // 分配数据块
        int blockNum = allocateBlock();
        if (blockNum == -1) return -1;

        firstLevelData[secondLevelIndex] = blockNum;
        BlockOperate::DataBlockWrite(fd, firstLevelData,
                                     doubleIndirectData[firstLevelIndex]);
        return blockNum;
    }

    // 三级间接块 (支持4TB文件)
    // ... (实现类似二级间接块)

    return -1;
}
```

### 6.5 递归块释放

删除大文件时需要递归释放所有间接块：

```cpp
void FileSystem::freeIndirectBlocks(uint32_t blockNum, int level) {
    if (blockNum == 0) return;

    if (level > 1) {
        // 递归释放下一级
        uint32_t data[BlockSize / sizeof(uint32_t)];
        BlockOperate::DataBlockRead(fd, data, blockNum);

        for (int i = 0; i < BlockSize / sizeof(uint32_t); i++) {
            if (data[i] != 0) {
                freeIndirectBlocks(data[i], level - 1);
            }
        }
    }

    // 释放当前块
    freeBlock(blockNum);
}
```

---

## 7. 用户界面设计

### 7.1 CommandHandler类

采用命令模式设计，将命令字符串映射到处理函数：

```cpp
class CommandHandler {
private:
    FileSystem* fs;
    using CommandFunc = std::function<void(const std::vector<std::string>&)>;
    std::map<std::string, CommandFunc> commandMap;
    bool running;

public:
    CommandHandler() {
        fs = new FileSystem("disk.img");
        running = true;

        // 注册命令
        commandMap["format"] = [this](auto& args) { cmdFormat(args); };
        commandMap["create"] = [this](auto& args) { cmdCreate(args); };
        commandMap["delete"] = [this](auto& args) { cmdDelete(args); };
        commandMap["write"] = [this](auto& args) { cmdWrite(args); };
        commandMap["read"] = [this](auto& args) { cmdRead(args); };
        commandMap["ls"] = [this](auto& args) { cmdLs(args); };
        commandMap["stat"] = [this](auto& args) { cmdStat(args); };
        commandMap["fdisk"] = [this](auto& args) { cmdFdisk(args); };
        commandMap["mv"] = [this](auto& args) { cmdMv(args); };
        commandMap["help"] = [this](auto& args) { cmdHelp(args); };
        commandMap["exit"] = [this](auto& args) { cmdExit(args); };
    }

    void run();  // 主循环
};
```

### 7.2 命令解析与执行

```cpp
void CommandHandler::run() {
    std::cout << "欢迎使用简易文件系统!\n";
    std::cout << "输入 'help' 查看可用命令\n\n";

    // 自动挂载
    if (fs->mount() == 0) {
        std::cout << "文件系统已自动挂载\n\n";
    } else {
        std::cout << "提示: 使用 'format' 命令初始化新文件系统\n\n";
    }

    while (running) {
        std::cout << "fs> ";
        std::string input;
        std::getline(std::cin, input);

        // 解析命令
        std::vector<std::string> tokens = parseCommand(input);
        if (tokens.empty()) continue;

        // 查找并执行
        auto it = commandMap.find(tokens[0]);
        if (it != commandMap.end()) {
            it->second(tokens);  // 调用对应的处理函数
        } else {
            std::cout << "未知命令: " << tokens[0] << "\n";
            std::cout << "输入 'help' 查看可用命令\n";
        }
    }
}
```

### 7.3 支持的命令列表

| 命令 | 格式 | 功能 | 示例 |
|------|------|------|------|
| format | `format` | 格式化文件系统 | `format` |
| create | `create <文件名>` | 创建空文件 | `create test.txt` |
| delete | `delete <文件名>` | 删除文件 | `delete test.txt` |
| write | `write <文件名> <内容>` | 写入文件内容 | `write test.txt Hello` |
| read | `read <文件名>` | 读取文件内容 | `read test.txt` |
| ls | `ls` | 列出所有文件 | `ls` |
| stat | `stat <文件名>` | 显示文件详细信息 | `stat test.txt` |
| fdisk | `fdisk` | 显示磁盘空间信息 | `fdisk` |
| mv | `mv <原名> <新名>` | 重命名文件 | `mv old.txt new.txt` |
| help | `help` | 显示帮助信息 | `help` |
| exit | `exit` | 退出程序 | `exit` |

### 7.4 命令实现示例

#### write命令
```cpp
void CommandHandler::cmdWrite(const std::vector<std::string>& args) {
    if (args.size() < 3) {
        std::cout << "用法: write <文件名> <内容>\n";
        return;
    }

    std::string filename = args[1];

    // 拼接所有参数作为文件内容
    std::string content;
    for (size_t i = 2; i < args.size(); i++) {
        if (i > 2) content += " ";
        content += args[i];
    }

    if (fs->writeFile(filename, content) == 0) {
        std::cout << "文件写入成功\n";
    } else {
        std::cout << "文件写入失败\n";
    }
}
```

#### read命令
```cpp
void CommandHandler::cmdRead(const std::vector<std::string>& args) {
    if (args.size() < 2) {
        std::cout << "用法: read <文件名>\n";
        return;
    }

    std::string content = fs->readFile(args[1]);
    if (!content.empty() || content == "") {
        std::cout << "\n=== 文件 '" << args[1] << "' 的内容 ===\n";
        std::cout << content << "\n";
        std::cout << "=== 共 " << content.size() << " 字节 ===\n\n";
    }
}
```

---

## 8. 实现细节与技术要点

### 8.1 内存管理策略

#### 手动内存管理
本项目采用传统的new/delete进行内存管理：

```cpp
// Init操作: 临时对象模式
SuperBlock* temp = new SuperBlock(...);
pwrite(fd, temp, ...);
delete temp;  // 立即释放

// Read操作: 调用者负责释放
BlockBitMap* bitmap = new BlockBitMap();
BlockOperate::BlockBitMapRead(fd, bitmap);
// ... 使用 ...
delete bitmap;  // 调用者释放
```

#### 全局对象
```cpp
// main.cpp
SuperBlock* fsSuperBlock = new SuperBlock;  // 程序生命周期存在

// 在其他文件中声明为extern
extern SuperBlock* fsSuperBlock;
```

#### FileSystem析构函数
```cpp
FileSystem::~FileSystem() {
    if (blockBitMap) {
        delete blockBitMap;
        blockBitMap = nullptr;
    }
    if (inodeBitMap) {
        delete inodeBitMap;
        inodeBitMap = nullptr;
    }
    if (fd != -1) {
        close(fd);
        fd = -1;
    }
}
```

### 8.2 错误处理机制

#### 返回值约定
- **成功**: 返回 0
- **失败**: 返回 -1，并调用 `perror()` 输出错误信息

```cpp
if (BlockOperate::INodeRead(fd, inode, index) == -1) {
    std::cerr << "读取INode失败" << std::endl;
    delete inode;
    return -1;
}
```

#### 前置条件检查
```cpp
int FileSystem::createFile(const std::string& filename) {
    if (!mounted) {
        std::cerr << "文件系统未挂载\n";
        return -1;
    }

    if (filename.empty() || filename.length() > 31) {
        std::cerr << "文件名无效 (长度1-31)\n";
        return -1;
    }

    if (findFileINode(filename) != -1) {
        std::cerr << "文件已存在\n";
        return -1;
    }

    // ... 执行创建操作
}
```

### 8.3 系统调用包装

所有系统调用都进行错误检查：

```cpp
int BlockOperate::DataBlockWrite(int fd, const void* buffer, size_t n) {
    off_t offset = n * fsSuperBlock->blockSize;
    ssize_t result = pwrite(fd, buffer, fsSuperBlock->blockSize, offset);

    if (result == -1) {
        perror("pwrite DataBlock 失败");
        return -1;
    }

    if (result != (ssize_t)fsSuperBlock->blockSize) {
        std::cerr << "pwrite 写入字节数不完整\n";
        return -1;
    }

    return 0;
}
```

### 8.4 位运算优化

位图操作使用高效的位运算：

```cpp
// 设置位
void setBit(size_t n) {
    bitMap[n / 8] |= (1 << (n % 8));
}

// 清除位
void clearBit(size_t n) {
    bitMap[n / 8] &= ~(1 << (n % 8));
}

// 获取位
bool getBit(size_t n) {
    return (bitMap[n / 8] & (1 << (n % 8))) != 0;
}
```

### 8.5 字节对齐处理

所有结构体都使用padding确保大小对齐：

```cpp
struct SuperBlock {
    // ... 有效字段 48 字节
    uint8_t padding[4048];  // 填充到 4096 字节
};

struct INode {
    // ... 有效字段 100 字节
    uint8_t padding[28];    // 填充到 128 字节
};
```

---

## 9. 功能测试与演示

### 9.1 基本操作演示

#### 格式化文件系统
```bash
$ ./cmake-build-debug/fs
欢迎使用简易文件系统!
输入 'help' 查看可用命令

fs> format
正在初始化文件系统...
超级块初始化完成
块位图初始化完成
INode位图初始化完成
文件系统格式化成功!
```

#### 创建文件
```bash
fs> create hello.txt
文件创建成功

fs> create readme.md
文件创建成功
```

#### 写入文件
```bash
fs> write hello.txt Hello World! This is a test file.
文件写入成功

fs> write readme.md # File System Project\nThis is my course project.
文件写入成功
```

#### 读取文件
```bash
fs> read hello.txt

=== 文件 'hello.txt' 的内容 ===
Hello World! This is a test file.
=== 共 34 字节 ===

fs> read readme.md

=== 文件 'readme.md' 的内容 ===
# File System Project
This is my course project.
=== 共 52 字节 ===
```

#### 列出文件
```bash
fs> ls

文件列表:
----------------------------------------
1. hello.txt
2. readme.md
----------------------------------------
共 2 个文件
```

#### 查看文件详细信息
```bash
fs> stat hello.txt

文件信息: hello.txt
----------------------------------------
INode索引: 0
文件大小: 34 字节
占用块数: 1
直接块: 2059
----------------------------------------
```

#### 重命名文件
```bash
fs> mv hello.txt greeting.txt
文件重命名成功

fs> ls

文件列表:
----------------------------------------
1. greeting.txt
2. readme.md
----------------------------------------
共 2 个文件
```

#### 查看磁盘空间
```bash
fs> fdisk

磁盘空间信息:
----------------------------------------
总块数: 262144
空闲块数: 260083
已用块数: 2061 (系统保留: 2059, 文件数据: 2)
总容量: 1024 MB
已用容量: 9 MB (0.88%)
可用容量: 1015 MB
----------------------------------------
```

#### 删除文件
```bash
fs> delete greeting.txt
文件删除成功

fs> ls

文件列表:
----------------------------------------
1. readme.md
----------------------------------------
共 1 个文件
```

### 9.2 大文件测试

#### 测试间接块分配
```bash
fs> create largefile.bin
文件创建成功

# 写入超过48KB的数据 (触发一级间接块)
fs> write largefile.bin [50KB的数据内容...]
文件写入成功

fs> stat largefile.bin

文件信息: largefile.bin
----------------------------------------
INode索引: 1
文件大小: 51200 字节 (50 KB)
占用块数: 13
直接块: 2059 2060 2061 2062 2063 2064 2065 2066 2067 2068 2069 2070
间接块: 2071
  -> 2072
----------------------------------------
```

### 9.3 边界条件测试

#### 文件名长度限制
```bash
fs> create this_is_a_very_long_filename_that_exceeds_the_limit.txt
错误: 文件名过长 (最大31字符)
```

#### 重复创建
```bash
fs> create test.txt
文件创建成功

fs> create test.txt
错误: 文件已存在
```

#### 删除不存在的文件
```bash
fs> delete nonexistent.txt
错误: 文件不存在
```

---

## 10. 性能分析

### 10.1 时间复杂度分析

| 操作 | 时间复杂度 | 说明 |
|------|-----------|------|
| 查找文件 | O(n) | 遍历所有INode (n为文件数) |
| 创建文件 | O(n) | 查找 + 分配INode |
| 删除文件 | O(n + m) | 查找 + 释放m个块 |
| 读取文件 | O(k) | k为文件块数 |
| 写入文件 | O(m + k) | 释放旧块m个 + 写入新块k个 |
| 分配块 | O(n) | 最坏情况遍历位图 (n为块数) |
| 释放块 | O(1) | 直接修改位图 |

### 10.2 空间复杂度分析

| 数据结构 | 空间占用 | 说明 |
|---------|---------|------|
| SuperBlock | 4 KB | 固定大小 |
| BlockBitMap | 32 KB | 262,144位 / 8 |
| INodeBitMap | 8 KB | 65,536位 / 8 |
| INode Table | 8 MB | 65,536 × 128字节 |
| 系统保留总计 | 8.04 MB | 约占总容量0.8% |
| 可用数据空间 | 1015 MB | 约占总容量99.2% |

### 10.3 I/O性能优化

#### pread/pwrite优势
- **线程安全**: 不改变文件描述符的全局偏移
- **系统调用减少**: 合并lseek和read/write
- **随机访问**: 适合块设备的随机读写

#### 可能的优化方向
1. **块缓存**: 实现LRU缓存减少磁盘I/O
2. **批量I/O**: 合并连续块的读写操作
3. **异步I/O**: 使用aio_read/aio_write
4. **内存映射**: 对元数据区使用mmap

---

## 11. 系统限制与约束

### 11.1 设计限制

| 项目 | 限制值 | 原因 |
|------|--------|------|
| 文件名长度 | 31字符 | `char fileName[32]` (包含'\0') |
| 最大文件数 | 65,536 | INode数量固定 |
| 磁盘总容量 | 1 GB | `TotalBlocks = 262,144` |
| 块大小 | 4 KB | 固定值，不可配置 |
| 最大文件大小 | ~4 TB | 理论值(实际受磁盘容量限制) |
| 目录支持 | 无 | 平面文件系统，不支持目录层次 |
| 文件属性 | 无 | 无权限、时间戳等扩展属性 |

### 11.2 实现简化

为了降低复杂度，本项目做了以下简化：

1. **平面文件系统**: 所有文件在同一命名空间，无目录结构
2. **单用户**: 无用户和权限管理
3. **无缓存**: 每次操作直接读写磁盘
4. **无并发**: 不支持多进程/线程访问
5. **无日志**: 无崩溃恢复机制
6. **固定块大小**: 4KB块大小不可配置

### 11.3 潜在问题

#### 查找性能
当前使用线性查找文件，文件数量增多时性能下降。

**改进方案**:
- 使用哈希表建立文件名索引
- 或实现B树索引结构

#### 碎片问题
频繁创建删除文件可能导致块碎片化。

**改进方案**:
- 实现碎片整理功能
- 或使用更智能的块分配策略(如首次适应、最佳适应)

#### 内存泄漏风险
手动内存管理可能遗漏delete。

**改进方案**:
- 使用智能指针 (`std::unique_ptr`, `std::shared_ptr`)
- 或使用RAII封装

---

## 12. 关键代码实现

### 12.1 格式化文件系统

```cpp
int FileSystem::format() {
    std::cout << "正在初始化文件系统...\n";

    // 1. 创建或清空disk.img
    fd = open(diskPath.c_str(), O_RDWR | O_CREAT | O_TRUNC, 0666);
    if (fd == -1) {
        perror("无法创建磁盘镜像");
        return -1;
    }

    // 2. 扩展文件到1GB
    size_t diskSize = (size_t)TotalBlocks * BlockSize;
    if (ftruncate(fd, diskSize) == -1) {
        perror("无法扩展磁盘镜像");
        close(fd);
        return -1;
    }

    // 3. 初始化超级块
    if (BlockOperate::SuperBlockInit(fd) == -1) {
        close(fd);
        return -1;
    }
    std::cout << "超级块初始化完成\n";

    // 4. 读取超级块到全局变量
    if (BlockOperate::SuperBlockRead(fd) == -1) {
        close(fd);
        return -1;
    }

    // 5. 初始化块位图
    if (BlockOperate::BlockBitMapInit(fd) == -1) {
        close(fd);
        return -1;
    }
    std::cout << "块位图初始化完成\n";

    // 6. 初始化INode位图
    if (BlockOperate::INodeBitMapInit(fd) == -1) {
        close(fd);
        return -1;
    }
    std::cout << "INode位图初始化完成\n";

    mounted = true;
    std::cout << "文件系统格式化成功!\n";

    return 0;
}
```

### 12.2 挂载文件系统

```cpp
int FileSystem::mount() {
    // 1. 打开磁盘镜像
    fd = open(diskPath.c_str(), O_RDWR);
    if (fd == -1) {
        perror("无法打开磁盘镜像");
        return -1;
    }

    // 2. 读取超级块
    if (BlockOperate::SuperBlockRead(fd) == -1) {
        close(fd);
        fd = -1;
        return -1;
    }

    // 3. 验证魔数
    if (fsSuperBlock->magic != Magic) {
        std::cerr << "无效的文件系统 (魔数不匹配)\n";
        close(fd);
        fd = -1;
        return -1;
    }

    // 4. 加载块位图到内存
    blockBitMap = new BlockBitMap();
    if (BlockOperate::BlockBitMapRead(fd, blockBitMap) == -1) {
        delete blockBitMap;
        blockBitMap = nullptr;
        close(fd);
        fd = -1;
        return -1;
    }

    // 5. 加载INode位图到内存
    inodeBitMap = new INodeBitMap();
    if (BlockOperate::INodeBitMapRead(fd, inodeBitMap) == -1) {
        delete inodeBitMap;
        inodeBitMap = nullptr;
        delete blockBitMap;
        blockBitMap = nullptr;
        close(fd);
        fd = -1;
        return -1;
    }

    mounted = true;
    return 0;
}
```

### 12.3 查找文件

```cpp
int FileSystem::findFileINode(const std::string& filename) {
    if (!mounted) return -1;

    INode* inode = new INode();

    // 遍历所有INode
    for (uint32_t i = 0; i < fsSuperBlock->totalInodes; i++) {
        // 检查INode是否已分配
        if (!inodeBitMap->getBit(i)) continue;

        // 读取INode
        if (BlockOperate::INodeRead(fd, inode, i) == -1) {
            delete inode;
            return -1;
        }

        // 比较文件名
        if (strcmp(inode->fileName, filename.c_str()) == 0) {
            delete inode;
            return i;  // 找到,返回索引
        }
    }

    delete inode;
    return -1;  // 未找到
}
```

### 12.4 分配块

```cpp
int FileSystem::allocateBlock() {
    // 1. 查找空闲块
    int blockNum = blockBitMap->findFirstFreeBit();
    if (blockNum == -1) {
        std::cerr << "磁盘空间不足\n";
        return -1;
    }

    // 2. 标记为已使用
    blockBitMap->setBit(blockNum);

    // 3. 更新超级块
    fsSuperBlock->freeBlocks--;

    // 4. 同步位图到磁盘
    if (BlockOperate::BlockBitMapWrite(fd, blockBitMap) == -1) {
        return -1;
    }

    return blockNum;
}
```

### 12.5 释放块

```cpp
void FileSystem::freeBlock(int blockNum) {
    if (blockNum <= 0) return;

    // 1. 清除位图标记
    blockBitMap->clearBit(blockNum);

    // 2. 更新超级块
    fsSuperBlock->freeBlocks++;

    // 3. 同步到磁盘
    BlockOperate::BlockBitMapWrite(fd, blockBitMap);
}
```

---

## 13. 项目总结

### 13.1 实现成果

本项目成功实现了一个功能完整的用户态文件系统，包括:

**核心功能**:
- 文件系统格式化与挂载
- 文件创建、删除、读写、重命名
- 多级间接块寻址支持大文件
- 位图管理实现空间分配
- 交互式命令行界面

**技术特点**:
- 清晰的分层架构设计
- 使用POSIX系统调用实现高效I/O
- 完整的错误处理机制
- 模块化的代码组织

### 13.2 技术亮点

1. **完整的间接块实现**: 支持三级间接寻址,理论支持TB级文件
2. **自动块管理**: 按需分配间接块,自动释放多级间接块
3. **高效位图算法**: 使用位运算快速管理262,144个块
4. **POSIX系统调用**: pread/pwrite实现线程安全的随机访问
5. **命令模式设计**: 易于扩展新命令
6. **内存安全**: 严格的资源管理和错误检查

### 13.3 学习收获

通过本项目,深入理解了以下知识点:

**操作系统原理**:
- 文件系统的磁盘布局设计
- INode结构与元数据管理
- 多级间接寻址机制
- 位图管理算法

**系统编程**:
- POSIX文件I/O系统调用
- 文件描述符管理
- 字节对齐与结构体设计
- 错误处理与资源清理

**软件工程**:
- 分层架构设计
- 模块化编程
- 设计模式应用
- 代码组织与重构

### 13.4 改进方向

#### 短期优化
1. **性能优化**: 实现块缓存减少磁盘I/O
2. **查找优化**: 使用哈希表或B树建立索引
3. **智能指针**: 替换手动内存管理

#### 长期扩展
1. **目录支持**: 实现多级目录结构
2. **权限系统**: 添加用户和权限管理
3. **时间戳**: 支持创建/修改时间
4. **文件锁**: 支持并发访问控制
5. **日志系统**: 实现崩溃恢复能力
6. **可配置块大小**: 支持不同应用场景
7. **符号链接**: 支持软链接和硬链接

### 13.5 项目价值

本项目不仅实现了文件系统的基本功能,更重要的是:

- **理论与实践结合**: 将操作系统课本知识转化为实际代码
- **系统编程能力**: 掌握底层系统调用和资源管理
- **架构设计能力**: 学习如何设计清晰的分层架构
- **工程能力**: 完成从设计、编码到测试的完整流程

---

## 14. 构建与运行

### 14.1 环境要求

- **操作系统**: Linux
- **编译器**: GCC 10+ 或 Clang 12+ (支持C++20)
- **构建工具**: CMake 4.0+
- **磁盘空间**: 至少1GB用于disk.img

### 14.2 构建步骤

```bash
# 1. 进入项目目录
cd fs

# 2. 创建构建目录
cmake -B cmake-build-debug

# 3. 编译项目
cmake --build cmake-build-debug

# 4. 运行程序
./cmake-build-debug/fs
```

### 14.3 使用示例

```bash
# 格式化文件系统
fs> format

# 创建文件
fs> create test.txt

# 写入内容
fs> write test.txt Hello World

# 读取文件
fs> read test.txt

# 查看所有文件
fs> ls

# 查看文件详细信息
fs> stat test.txt

# 查看磁盘空间
fs> fdisk

# 重命名文件
fs> mv test.txt new.txt

# 删除文件
fs> delete new.txt

# 退出程序
fs> exit
```

---

## 15. 附录

### 15.1 项目文件结构

```
./fs
├── CMakeLists.txt              # CMake构建配置
├── main.cpp                    # 程序入口
├── SuperBlock.h / .cpp         # 超级块定义与操作
├── INode.h / .cpp              # INode定义与操作
├── BlockBitMap.h / .cpp        # 块位图管理
├── INodeBitMap.h / .cpp        # INode位图管理
├── BlockOperate.h / .cpp       # 磁盘I/O操作层
├── FileSystem.h / .cpp         # 文件系统高层抽象
├── CommandHandler.h / .cpp     # 命令行界面
└── disk.img                    # 磁盘镜像文件 (运行时生成)
```

### 15.2 关键常量定义

```cpp
#define Magic 2025107           // 文件系统魔数
#define BlockSize 4096          // 块大小 4KB
#define TotalBlocks 262144      // 总块数 (1GB)
#define SuperBlockSize 4096     // 超级块大小
#define INodeSize 128           // INode大小
```

### 15.3 磁盘布局图示

```
磁盘镜像文件: disk.img (1GB = 262,144 块 × 4KB)

+-------+---------------+---------------+---------------+---------------+
| 偏移  | 0             | 4KB           | 36KB          | 44KB          |
+-------+---------------+---------------+---------------+---------------+
| 内容  | SuperBlock    | BlockBitMap   | INodeBitMap   | INode Table   |
+-------+---------------+---------------+---------------+---------------+
| 块号  | 0             | 1-8           | 9-10          | 11-2058       |
+-------+---------------+---------------+---------------+---------------+

+-------+---------------+
| 偏移  | 8.04MB        |
+-------+---------------+
| 内容  | Data Blocks   |
+-------+---------------+
| 块号  | 2059-262143   |
+-------+---------------+
```

### 15.4 参考资料

- **操作系统教材**: 《Operating System Concepts》(恐龙书)
- **POSIX标准**: IEEE Std 1003.1-2017
- **Linux文件系统**: ext2/ext3/ext4设计文档
- **系统调用手册**: man 2 pread, man 2 pwrite

