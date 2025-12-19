cmake_minimum_required(VERSION 4.0)
project(fs)

set(CMAKE_CXX_STANDARD 20)

add_executable(fs main.cpp
        SuperBlock.cpp
        SuperBlock.h
        INode.cpp
        INode.h
        BlockOperate.cpp
        BlockOperate.h
        BlockBitMap.cpp
        BlockBitMap.h
        INodeBitMap.cpp
        INodeBitMap.h
        CommandHandler.cpp
        CommandHandler.h
        FileSystem.cpp
        FileSystem.h)
