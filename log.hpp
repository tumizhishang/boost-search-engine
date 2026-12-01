#pragma once

#include <iostream>
#include <string>
#include <ctime>

// 日志等级
#define NORMAL   1
#define WORNING  2
#define DEBUG    3
#define FATAL    4

#define LOG(LEVEL, MESSAGE) log(#LEVEL, MESSAGE, __FILE__, __LINE__)
// # 字符串化; __FILE__ 及 __LINE__ : 当前源文件名 及 当前代码所在行号

//
/*
 日志等级、错误信息、文件名、错误行
 */
void log(std::string level, std::string message, std::string file, int line)
{
    std::cout << "[" << level << "]" << "[" << time(nullptr) << "]" << "[" << message << "]" << "[" << file << ": " << line <<"]" << std::endl;
}