//
// Created by laning on 2025/10/6.
//

#ifndef FS_BLOCKOPERATE_H
#define FS_BLOCKOPERATE_H
#include <cstdint>
#include <fcntl.h>     // open(), O_RDONLY, O_RDWR, O_CREAT 等
#include <unistd.h>    // close(), read(), write(), pread(), pwrite()
#include <sys/types.h> // off_t, ssize_t
#include <sys/stat.h>  // mode_t (用于 open 的权限)
#include <cstdio>      // perror
#include <iostream>

#include "SuperBlock.h"
#include "BlockBitMap.h"
#include "INodeBitMap.h"
#include "INode.h"

extern SuperBlock* fsSuperBlock;
using namespace std;

class BlockOperate
{
    public:
        BlockOperate();
        ~BlockOperate();
        // 超级块操作
        static int SuperBlockInit(int );
        static int SuperBlockRead(int );
        static int SuperBlockWrite(int );

        // 块位图操作
        static int BlockBitMapInit(int );
        static int BlockBitMapRead(int, BlockBitMap* );
        static int BlockBitMapWrite(int, BlockBitMap* );

        // INode位图操作
        static int INodeBitMapInit(int);
        static int INodeBitMapRead(int, INodeBitMap* );
        static int INodeBitMapWrite(int, INodeBitMap* );

        // INode操作
        static int INodeInit(int, size_t );
        static int INodeRead(int, INode*, size_t );
        static int INodeWrite(int, const INode*, size_t );

        // 数据块操作
        static int DataBlockInit(int , size_t );
        static int DataBlockRead(int , void* , size_t );
        static int DataBlockWrite(int ,const void* ,size_t );
};


#endif //FS_BLOCKOPERATE_H