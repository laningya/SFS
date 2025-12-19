//
// Created by laning on 2025/10/11.
//

#ifndef FS_COMMANDHANDLER_H
#define FS_COMMANDHANDLER_H

#include <string>
#include <vector>
#include <map>
#include <functional>
#include <iostream>
#include <sstream>
#include "FileSystem.h"

class CommandHandler
{
private:
    // 文件系统实例
    FileSystem* fs;

    // 命令函数类型定义
    using CommandFunc = std::function<void(const std::vector<std::string>&)>;

    // 命令映射表
    std::map<std::string, CommandFunc> commandMap;

    // 运行状态
    bool running;

    // 解析输入的命令行
    std::vector<std::string> parseCommand(const std::string& input);

    // 各个命令的实现
    void cmdFormat(const std::vector<std::string>& args);
    void cmdCreate(const std::vector<std::string>& args);
    void cmdDelete(const std::vector<std::string>& args);
    void cmdWrite(const std::vector<std::string>& args);
    void cmdRead(const std::vector<std::string>& args);
    void cmdLs(const std::vector<std::string>& args);
    void cmdStat(const std::vector<std::string>& args);
    void cmdFdisk(const std::vector<std::string>& args);
    void cmdMv(const std::vector<std::string>& args);
    void cmdHelp(const std::vector<std::string>& args);
    void cmdExit(const std::vector<std::string>& args);

public:
    CommandHandler();
    ~CommandHandler();

    // 初始化命令映射
    void initCommands();

    // 执行命令
    void executeCommand(const std::string& cmdLine);

    // 主循环 - 持续接收并处理命令
    void run();

    // 检查是否正在运行
    bool isRunning() const { return running; }
};

#endif //FS_COMMANDHANDLER_H