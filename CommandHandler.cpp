//
// Created by laning on 2025/10/11.
//

#include "CommandHandler.h"

CommandHandler::CommandHandler() : running(false)
{
    fs = new FileSystem();
    initCommands();
}

CommandHandler::~CommandHandler()
{
    delete fs;
}

void CommandHandler::initCommands()
{
    // 绑定所有命令到对应的处理函数
    commandMap["format"] = [this](const std::vector<std::string>& args) { cmdFormat(args); };
    commandMap["create"] = [this](const std::vector<std::string>& args) { cmdCreate(args); };
    commandMap["delete"] = [this](const std::vector<std::string>& args) { cmdDelete(args); };
    commandMap["write"] = [this](const std::vector<std::string>& args) { cmdWrite(args); };
    commandMap["read"] = [this](const std::vector<std::string>& args) { cmdRead(args); };
    commandMap["ls"] = [this](const std::vector<std::string>& args) { cmdLs(args); };
    commandMap["stat"] = [this](const std::vector<std::string>& args) { cmdStat(args); };
    commandMap["fdisk"] = [this](const std::vector<std::string>& args) { cmdFdisk(args); };
    commandMap["mv"] = [this](const std::vector<std::string>& args) { cmdMv(args); };
    commandMap["help"] = [this](const std::vector<std::string>& args) { cmdHelp(args); };
    commandMap["exit"] = [this](const std::vector<std::string>& args) { cmdExit(args); };
}

std::vector<std::string> CommandHandler::parseCommand(const std::string& input)
{
    std::vector<std::string> tokens;
    std::istringstream iss(input);
    std::string token;

    while (iss >> token) {
        tokens.push_back(token);
    }

    return tokens;
}

void CommandHandler::executeCommand(const std::string& cmdLine)
{
    // 解析命令行
    std::vector<std::string> tokens = parseCommand(cmdLine);

    if (tokens.empty()) {
        return;  // 空命令，直接返回
    }

    std::string cmd = tokens[0];
    std::vector<std::string> args(tokens.begin() + 1, tokens.end());

    // 查找并执行命令
    auto it = commandMap.find(cmd);
    if (it != commandMap.end()) {
        it->second(args);  // 执行对应的命令函数
    } else {
        std::cout << "未知命令: " << cmd << std::endl;
        std::cout << "输入 'help' 查看可用命令列表" << std::endl;
    }
}

void CommandHandler::run()
{
    running = true;
    std::string input;

    std::cout << "欢迎使用简易文件系统!" << std::endl;
    std::cout << "输入 'help' 查看可用命令" << std::endl;
    std::cout << std::endl;

    // 尝试自动挂载文件系统
    std::cout << "尝试自动挂载文件系统..." << std::endl;
    if (fs->mount() == -1) {
        std::cout << "自动挂载失败。请先使用 'format' 命令格式化文件系统。" << std::endl;
    }
    std::cout << std::endl;

    while (running) {
        std::cout << "fs> ";  // 命令提示符
        std::getline(std::cin, input);

        if (!std::cin) {  // 处理 EOF (Ctrl+D)
            std::cout << std::endl;
            break;
        }

        executeCommand(input);
    }

    std::cout << "再见!" << std::endl;
}

// ========== 各个命令的实现 ==========

void CommandHandler::cmdFormat(const std::vector<std::string>& args)
{
    std::cout << "正在格式化文件系统..." << std::endl;
    if (fs->format() == 0) {
        std::cout << "文件系统格式化成功！" << std::endl;
    } else {
        std::cout << "文件系统格式化失败！" << std::endl;
    }
}

void CommandHandler::cmdCreate(const std::vector<std::string>& args)
{
    if (args.empty()) {
        std::cout << "用法: create <文件名>" << std::endl;
        return;
    }
    if (fs->createFile(args[0]) == 0) {
        std::cout << "文件 '" << args[0] << "' 创建成功！" << std::endl;
    } else {
        std::cout << "文件 '" << args[0] << "' 创建失败！" << std::endl;
    }
}

void CommandHandler::cmdDelete(const std::vector<std::string>& args)
{
    if (args.empty()) {
        std::cout << "用法: delete <文件名>" << std::endl;
        return;
    }
    if (fs->deleteFile(args[0]) == 0) {
        std::cout << "文件 '" << args[0] << "' 删除成功！" << std::endl;
    } else {
        std::cout << "文件 '" << args[0] << "' 删除失败！文件可能不存在。" << std::endl;
    }
}

void CommandHandler::cmdWrite(const std::vector<std::string>& args)
{
    if (args.size() < 2) {
        std::cout << "用法: write <文件名> <内容>" << std::endl;
        return;
    }

    std::string filename = args[0];
    // 将剩余参数拼接为内容
    std::string content;
    for (size_t i = 1; i < args.size(); i++) {
        if (i > 1) content += " ";
        content += args[i];
    }

    if (fs->writeFile(filename, content) == 0) {
        std::cout << "成功写入 " << content.size() << " 字节到文件 '" << filename << "'" << std::endl;
    } else {
        std::cout << "写入文件 '" << filename << "' 失败！" << std::endl;
    }
}

void CommandHandler::cmdRead(const std::vector<std::string>& args)
{
    if (args.empty()) {
        std::cout << "用法: read <文件名>" << std::endl;
        return;
    }
    std::string content = fs->readFile(args[0]);
    // readFile 返回空字符串可能是因为文件不存在或文件为空
    // 这里简化处理，直接显示内容
    std::cout << "=== 文件 '" << args[0] << "' 的内容 ===" << std::endl;
    std::cout << content << std::endl;
    std::cout << "=== 共 " << content.size() << " 字节 ===" << std::endl;
}

void CommandHandler::cmdLs(const std::vector<std::string>& args)
{
    fs->listFiles();
}

void CommandHandler::cmdStat(const std::vector<std::string>& args)
{
    if (args.empty()) {
        std::cout << "用法: stat <文件名>" << std::endl;
        return;
    }
    fs->statFile(args[0]);
}

// void CommandHandler::cmdDf(const std::vector<std::string>& args)
// {
//     std::cout << "[df] 显示磁盘空间使用情况 (未实现)" << std::endl;
//     // TODO: 调用 FileSystem::diskFree()
// }
void CommandHandler::cmdFdisk(const std::vector<std::string>& args)
{
    fs->diskInfo();
}
void CommandHandler::cmdMv(const std::vector<std::string>& args)
{
    if (args.size() < 2) {
        std::cout << "用法: mv <原文件名> <新文件名>" << std::endl;
        return;
    }
    if (fs->renameFile(args[0], args[1]) == 0) {
        std::cout << "文件 '" << args[0] << "' 重命名为 '" << args[1] << "' 成功！" << std::endl;
    } else {
        std::cout << "文件重命名失败！" << std::endl;
    }
}


void CommandHandler::cmdHelp(const std::vector<std::string>& args)
{
    std::cout << "可用命令列表:" << std::endl;
    std::cout << "  format              - 格式化文件系统" << std::endl;
    std::cout << "  create <文件名>     - 创建新文件" << std::endl;
    std::cout << "  delete <文件名>     - 删除文件" << std::endl;
    std::cout << "  write <文件名> <内容> - 写入文件内容" << std::endl;
    std::cout << "  read <文件名>       - 读取文件内容" << std::endl;
    std::cout << "  ls                  - 列出所有文件" << std::endl;
    std::cout << "  stat <文件名>       - 显示文件详细信息" << std::endl;
    std::cout << "  fdisk               - 显示磁盘分区信息" << std::endl;
    std::cout << "  mv <原文件名> <新文件名> - 重命名文件" << std::endl;
    std::cout << "  help                - 显示此帮助信息" << std::endl;
    std::cout << "  exit                - 退出程序" << std::endl;
}

void CommandHandler::cmdExit(const std::vector<std::string>& args)
{
    std::cout << "正在退出..." << std::endl;
    running = false;
}