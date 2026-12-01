#include <iostream>
#include <string>
#include <vector>
#include <boost/filesystem.hpp>

#include "util.hpp"

const std::string src_path = "data/input";
const std::string output = "data/raw_html/raw.txt";

typedef struct DocInfo
{
    std::string title;      // html标题(title)
    std::string content;    // html内容(body)
    std::string url;        // html在官网中的url
}DocInfo_t;

/* 
 参数说明:
 const & : 输入
 * : 输出
 & : 输入/出
*/

bool EnumFile(const std::string &src_path, std::vector<std::string> *files_list);
bool ParseHtml(const std::vector<std::string> &files_list, std::vector<DocInfo_t> *results);
bool SaveHtml(const std::vector<DocInfo_t> &results, const std::string &output); // &output 输入型参数


int main()
{
    std::vector<std::string> files_list;
    // 1.递归式地把每个html文件名带路径，保存到files_list中，方便后期进行文件读取
    if(!EnumFile(src_path, &files_list))
    {
        std::cout << "enum file name error!" << std::endl;
        return 1;
    }

    // 2.根据files_list读取每个文件的内容，并解析
    std::vector<DocInfo_t> results;
    if(!ParseHtml(files_list, &results))
    {
        std::cerr << "parse html error" << std::endl;
        return 2;
    }

    // 3.将解析完毕的文件内容, 写入output, 并以\3作为每个文件的分隔符
    if(!SaveHtml(results, output))
    {
        std::cerr << "save html error" << std::endl;
        return 3;
    }
    return 0;
}

// 保存文件路径
bool EnumFile(const std::string &src_path, std::vector<std::string> *files_list)
{
    // 1: 检查文件路径合法性
    namespace fs = boost::filesystem;
    fs::path root_path(src_path);
    if(!fs::exists(root_path))
    {
        std::cerr << src_path << "not exists" << std::endl;
        return false;
    }

    // 2: 文件存在，递归遍历
    // 定义一个空迭代器，用于判断递归结束条件
    fs::recursive_directory_iterator end;
    /*
     递归迭代器按文件系统提供的顺序遍历目录内容，不保证排序
     (Linux的ext4: 哈希表, 遍历时就是哈希桶的顺序, 毫无字典规律)
    */
    for(fs::recursive_directory_iterator iter(root_path); iter != end; iter++) 
    {
        // (1) 过滤出常规文件(html属于普通文件)
        if(!fs::is_regular_file(*iter)) continue;
        // (2) 过滤出.html后缀文件
        if(iter->path().extension() != ".html") continue;

        //std::cout << "debug: " << iter->path().string() << std::endl; // 测试: 打印所有合法路径
        // 2.1 文件合法, 尾插到files_list中，便于后续文本分析
        files_list->push_back(iter->path().string());
    }

    return true;
}

// question: 这三个函数为什么要加static
// 提取title
static bool ParseTitle(const std::string file, std::string *title)
{
    // 区间: 前闭后开
    // (1) 定位title起始位置
    std::size_t begin = file.find("<title>");
    if(begin == std::string::npos) return false;
    // (2) 定位title结束位置
    std::size_t end = file.find("</title>");
    if(end == std::string::npos) return false;

    begin += std::string("<title>").size(); // 通过临时对象将指针定位到正确位置
    if(begin > end) return false; // 健壮性; 我认为=(空title)也可以过滤掉(暂作保留)

    // (3) 提取title内容
    *title = file.substr(begin, end - begin);

    return true;
}

// 提取content(状态机)
static bool ParseContent(const std::string file, std::string *content)
{
    // 去标签: 基于简易状态机
    enum status
    {
        LABLE,
        CONTENT
    };

    enum status s = LABLE; // html文件默认从标签开始
    for(char c : file) // 没必要用引用接收: file 是按值传递(copy), 取引用没有意义
    {
        switch (s)
        {
        case LABLE:
            if(c == '>') s = CONTENT; 
            break;
        case CONTENT:
            if(c == '<') s = LABLE; // 解决: 标签后紧跟标签
            else
            {
                // 问题(保留): 需要去掉原始文件中的 \n, 我们希望\n用于html解析之后文本的分隔符
                if(c == '\n') c = ' ';
                content->push_back(c);
            }
            break;
        default:
            break;
        }
    }
    return true;
}

// 
static bool ParseUrl(const std::string &file_path, std::string *url)
{
    std::string url_head = "https://www.boost.org/doc/libs/1_78_0/doc/html";
    std::string url_tail = file_path.substr(src_path.size());
    *url = url_head + url_tail;
    return true;
}

// For Debug
static void ShowDoc(const DocInfo_t &doc)
{
    std::cout << "title: " << doc.title << std::endl;
    std::cout << "comment: " << doc.content << std::endl;
    std::cout << "url: " << doc.url << std::endl;
}

// 构建url
bool ParseHtml(const std::vector<std::string> &files_list, std::vector<DocInfo_t> *results)
{
    // 1 读取文件ReadFile(), 将文件内容临时保存
    for(const std::string &file : files_list)
    {
        std::string file_res;
        if(!ns_util::FileUtil::ReadFile(file, &file_res)) continue;

        DocInfo_t doc; // 保存html文件解析后的内容
        // 1.1 解析指定文件, 提取title
        if(!ParseTitle(file_res, &doc.title))
        {
            continue;
        }
        // 1.2 解析指定文件, 提取content
        if(!ParseContent(file_res, &doc.content))
        {
            continue;
        }
        // 1.3 解析指定文件路径, 构建url
        if(!ParseUrl(file, &doc.url))
        {
            continue;
        }

        // 2 解析任务已完成，将doc插入到results统一管理
        results->push_back(std::move(doc)); // bug: html内容较大，尾插时发生拷贝，效率较低(TODO)
        /*
         通过move的右值引用
         移动构造，提高效率
        */
        // For Debug
        //ShowDoc(doc);
        //break;
    }
    return true;
}

bool SaveHtml(const std::vector<DocInfo_t> &results, const std::string &output)
{
#define SEP '\3'
    // 1 打开文件(只写)
    std::ofstream out(output, std::ios::out | std::ios::binary); // 二进制写入: 原封不动字节写入(控制字符不被转化)，方便后续操作
    if(!out.is_open())
    {
        std::cerr << "open " << output << " failed!" << std::endl;
        return false;
    }

    // 2 将解析后的内容按照指定格式写入raw.txt文件中
    for(auto &item : results)
    {
        std::string out_string;
        out_string = item.title;
        out_string += SEP;
        out_string += item.content;
        out_string += SEP;
        out_string += item.url;
        out_string += '\n';
        out.write(out_string.c_str(), out_string.size());
    }
    out.close();
    return true;
}