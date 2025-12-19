#include "SuperBlock.h"
#include "CommandHandler.h"

SuperBlock* fsSuperBlock = new SuperBlock;

int main()
{
    // 创建并启动命令处理器
    CommandHandler handler;
    handler.run();

    return 0;
}