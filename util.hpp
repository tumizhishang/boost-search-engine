#ifndef __UTIL_HPP__
#define __UTIL_HPP__

#include <iostream>
#include <string>
#include <vector>
#include <algorithm>
#include <unordered_map>
#include <mutex>
#include <fstream>
#include <boost/algorithm/string.hpp> // split
#include "cppjieba/Jieba.hpp"
#include "log.hpp"


namespace ns_util
{
    // 读文件类工具
    class FileUtil
    {
    public:
        static bool ReadFile(const std::string &file_path, std::string *out)
        {
            // (1) 通过文件输入流打开目标文件
            std::ifstream in(file_path, std::ios::in); // 打开文件输入流(只读)
            if(!in.is_open())
            {
                std::cerr << "open file " << file_path << " error" << std::endl;
                return false;
            }

            // (2) 按行获取字符串直至文件结尾并保存至 line 中
            std::string line;
            while(std::getline(in, line)) *out += line; // 从流中按行获取字符串
            /*
             getline的返回值：istream& 可以用于while条件的判断: std::istream 类型本身可以隐式转换为 bool
             std::istream 重载了 operator bool()
             getline 返回的 istream 会在 while 条件判断时隐式转换为 bool, 触发 operator bool(), 它根据流状态决定 true/false
            */

            in.close();
            return true;
        }
    };

    // 字符串切分类工具
    class StringUtil
    {
    public:
        // 字符串切割
        static void Split(const std::string &target, std::vector<std::string> *out, const std::string &sep)
        {
            //boost库中的split接口: 对字符串做分割
            boost::split(*out, target, boost::is_any_of(sep), boost::token_compress_on);
            /* 
             boost::split(Collection &Result, const Range &Input, Predicate, token_compress_mode_type mode = token_compress_off);
             参数依次为: 输出容器, 要分割的字符串, 分隔符选择器, 是否连续压缩分隔符(默认token_compress_off)
             涉及到
             模板参数实例化: 推导不会把数组退化(decay)成指针. 它会保留数组的元素类型作为模板类型()
             谓词对象: 能像函数一样用的对象(对象重载了operator())
             值得深究
            */
        }
    };

    // jieba词库
    const char* const DICT_PATH = "./dict/jieba.dict.utf8";
    const char* const HMM_PATH = "./dict/hmm_model.utf8";
    const char* const USER_DICT_PATH = "./dict/user.dict.utf8";
    const char* const IDF_PATH = "./dict/idf.utf8";
    const char* const STOP_WORD_PATH = "./dict/stop_words.utf8";
    // jieba分词
    class JiebaUtil
    {
    private:
        // // static 把 jieba 变成类级单例, 所有代码共享它
        // static cppjieba::Jieba jieba;
        cppjieba::Jieba jieba;
        std::unordered_map<std::string, bool> stop_words; // 暂停词(只需要一份，单例即可)
    private:
        // 初始化
        JiebaUtil():jieba(DICT_PATH, HMM_PATH, USER_DICT_PATH, IDF_PATH, STOP_WORD_PATH)
        {}
        JiebaUtil(const JiebaUtil&) = delete;

        static JiebaUtil* instance; // 单例指针
    public:
        // 获取单例指针
        static JiebaUtil* get_instance()
        {
            static std::mutex mtx;
            // 双重检查锁定
            if(nullptr == instance) // 大多数时候 instance 已经存在，避免加锁
            {
                mtx.lock();
                if(nullptr == instance) // 保证只有一个线程真正创建实例
                {
                    instance = new JiebaUtil();
                    instance->InitJiebaUtil();
                }
                mtx.unlock();
            }
            return instance;
        }
        
        // 加载暂停词
        void InitJiebaUtil()
        {
            std::ifstream in(STOP_WORD_PATH);
            if(!in.is_open())
            {
                LOG(FATAL, "load stop words file error!");
                return;
            }

            std::string line;
            while(std::getline(in, line)) stop_words.insert({line, true});
            in.close();
        }

        // 去掉暂停词
        void CutStringHelper(const std::string &src, std::vector<std::string> *out)
        {
            jieba.CutForSearch(src, *out);
            /*
              原实现: iter = out->erase(iter) 逐个删除停用词。
              vector::erase 每删一个元素都要把其后的元素整体前移, 整体是 O(n^2):
              实测 49KB 正文(约 1.8 万个词)仅过滤就要 13 秒,
              全量 8141 篇语料建索引约需 110 分钟。

              改为 remove_if 一次压缩搬移, 复杂度 O(n), 语义完全等价:
                - 同样删除"全部"停用词
                - 同样保持剩余词的原始顺序(remove_if 是稳定划分)
            */
            out->erase(std::remove_if(out->begin(), out->end(),
                [this](const std::string &word) {
                    return stop_words.find(word) != stop_words.end();
                }),
                out->end());
        }
    public:
        static void CutString(const std::string &src, std::vector<std::string> *out)//函数访问static成员需要加static
        {
            ns_util::JiebaUtil::get_instance()->CutStringHelper(src, out);
            // jieba.CutForSearch(src, *out);
        } 
    };
    // // JiebaUtil 类域是告诉编译器, jieba 属于哪个类的成员 这也是C++标准要求
    // cppjieba::Jieba JiebaUtil::jieba(DICT_PATH, HMM_PATH, USER_DICT_PATH, IDF_PATH, STOP_WORD_PATH);
    JiebaUtil *JiebaUtil::instance = nullptr;
}

#endif