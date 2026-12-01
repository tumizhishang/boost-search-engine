#ifndef __INDEX_HPP__
#define __INDEX_HPP__

#include <iostream>
#include <string>
#include <vector>
#include <fstream>
#include <unordered_map>
#include <mutex> // 锁
#include "util.hpp"
#include "log.hpp"

namespace ns_index
{
    // 正排索引元素
    struct DocInfo
    {
        std::string title;      // html标题(title)
        std::string content;    // html内容(body)
        std::string url;        // html在官网中的url
        uint64_t doc_id;        // htmlID(便于构建倒排索引ID, 二者是一致的)
    };

    // 倒排索引元素
    struct InvertedElem
    {
        int doc_id;             // htmlID
        std::string word;       // 关键字
        uint64_t weight;        // 权重(搜索后呈现的顺序)
    };

    // 倒排拉链
    typedef std::vector<InvertedElem> InvertedList; // 个人思考: 用list在server使用sort排序时的效率会不会更高一些

    class Index
    {
    private:
        // 正排索引以数组作为数据结构: 数组下标天然可以作为文档的ID
        std::vector<DocInfo> forward_index; // 正排索引
        // 倒排索引: 一个关键子对应一组(个)InvertedElem, 即: 关键字与倒排拉链的映射关系
        std::unordered_map<std::string, InvertedList> inverted_index; // 倒排索引
    private:
        Index(){} // 只允许类内部使用(不允许加delete, 类内部需要构造一份单例)
        Index(const Index&) = delete;   // delete (C++11) 告诉编译器: 函数存在, 但禁止使用(包括 类内部/友元/模板中)
        Index &operator=(const Index&) = delete; // 同上
        static Index* instance;
        static std::mutex mtx; // 锁(why: 为什么加static)
        /*
         通过这种方式
         1.实现单例
         2.使用全静态工具类
        */
    public:
        ~Index(){}
    public:
        // 获取Index实例
        static Index* GetInstance()
        {
            if(nullptr == instance) // 过滤掉大部分加锁申请: 只有第一次nullptr申请单例, 以后该层判断不进入 那为什么要这么做呢？
            {
                /*
                 多线程中存在线程安全问题, 需要加锁保护
                 可以使用POSIX Threads(Pthreads)
                 这里使用: include <mutex>
                 关于线程与锁目前是我的知识漏洞, 暂时先用, 先把整个项目搭起来
                 后面学习后, 回来再作理解 -- 谨记
                */
                mtx.lock(); // 加锁
                if(nullptr == instance)
                {
                    instance = new Index(); // 
                }
                mtx.unlock(); // 解锁
            }
            
            return instance;
        }
        // 获取正排索引: doc_id -> 文档内容
        DocInfo *GetForwardIndex(uint64_t doc_id)
        {
            // 判断ID合法性
            if(doc_id >= forward_index.size()) // >= 下标要-1, 所以用=
            {
                std::cerr << "error: doc_id out range!" << std::endl;
                return nullptr;
            }
            return &forward_index[doc_id];
        }

        // 获取倒排索引: 关键字 -> 倒排拉链
        InvertedList *GetInvertedIndex(const std::string &word)
        {
            auto iter = inverted_index.find(word);
            if(iter == inverted_index.end())
            {
                // std::cerr << word << " have no InvertedList" << std::endl;
                LOG(WORNING, word + " have no InvertedList");
                return nullptr;
            }
            return &(iter->second);
        }

        // 构建索引: 将raw_txt中的去标签后的数据, 构建正排/倒排索引
        bool BuildIndex(const std::string &input)
        {
            // (1) 读取清洗好的文本数据
            std::ifstream in(input, std::ios::in | std::ios::binary);
            if(!in.is_open())
            {
                std::cerr << "open " << input << " failed!" << std::endl;
                return false;
            }
            // (2) 构建正排索引
            std::string line;
            int count = 0; // Debug: 索引完成条数(共计8141)
            while(std::getline(in, line))
            {
                DocInfo *doc = BuildForwardIndex(line);
                if(doc == nullptr)
                {
                    std::cerr << "build " << line << " failed!" << std::endl;
                    continue; // 继续下一条数据的索引(没必要终止)
                }
                BuildInvertedIndex(*doc);
                /*
                 其他建议: 进度条方式(花里胡哨, 可以不写)
                */
                count++;
                if(count % 50 == 0)
                    // std::cout << "当前已经建立的索引文档: " << count << std::endl;
                    LOG(NORMAL, "当前已经建立的索引文档" + std::to_string(count));
            }
            return true;
        }
        private:
            // 创建正排索引
            DocInfo *BuildForwardIndex(const std::string &line)
            {
                // 1 解析line, 进行字符串切分: title content url
                const std::string sep = "\3";
                std::vector<std::string> results; // 保存三段内容
                ns_util::StringUtil::Split(line, &results, sep);
                if(results.size() != 3) return nullptr; // 预期: 切分为3段内容, 如果不符, 返回nullptr即可(不关心细节)
                
                // 2 将切分的内容保存到DocInfo中
                DocInfo doc;
                doc.title = results[0];
                doc.content = results[1];
                doc.url = results[2];
                doc.doc_id = forward_index.size(); // htmlID默认从0开始(先保存, 再插入)
                // 3 将DocInfo尾插到forward_index(vector)
                forward_index.push_back(std::move(doc)); // 右值引用, 移动构造, 提高效率
                return &forward_index.back(); // 返回组后一个元素
            }

            // 创建倒排索引
            bool BuildInvertedIndex(const DocInfo &doc)
            {
                // 1 分词 + 词频统计             
                struct word_cnt
                {
                    int title_cnt;
                    int content_cnt;
                    word_cnt() // 默认构造为0, 方便后续使用
                    :title_cnt(0)
                    ,content_cnt(0)
                    {};
                };
                
                std::unordered_map<std::string, word_cnt> word_map; // 暂存 词与次数 的映射关系
                // (1) title
                std::vector<std::string> title_words;
                ns_util::JiebaUtil::CutString(doc.title, &title_words); // 分词核心逻辑

                // // for debug
                // if(5464 == doc.doc_id)
                // {
                //     for(auto &s : title_words)
                //     {
                //         std::cout << "title: " << s << std::endl;
                //     }
                // }

                for(std::string s : title_words) // 不期望修改原字符串(不加&)
                {
                    /*
                     实际上: 搜索时, 大小写不敏感: HELLO/hello/hEllO
                     当用户在输入时也要进行本操作
                     这里我们都转换成小写即可
                     接口: boost::to_lower
                    */
                    boost::to_lower(s);
                    word_map[s].title_cnt++; // unordered_map的operator[]的功能: 有则返回(进行++)， 无则新建(然后++)
                }
                // (2) content
                std::vector<std::string> content_words;
                ns_util::JiebaUtil::CutString(doc.content, &content_words);

                // // for debug
                // if(5464 == doc.doc_id)
                // {
                //     for(auto &s : content_words)
                //     {
                //         std::cout << "content: " << s << std::endl;
                //     }
                // }

                for(std::string s : content_words) // 同上
                {
                    boost::to_lower(s); // 同上
                    word_map[s].content_cnt++;
                }

#define X 10
#define Y 1
                // 3 计算相关性并插入倒排拉链
                for(auto &word_pair : word_map)
                {
                    InvertedElem item;
                    item.doc_id = doc.doc_id;
                    item.word = word_pair.first;
                    item.weight = (X - 1) * word_pair.second.title_cnt + Y * word_pair.second.content_cnt; // 权重随便定义的
                    // (X - 1) title中出现了多少次检索词, 权重就需要减去该次数
                    /*
                     如果title中匹配到了检索词(次数), 权重需要减去该次数
                     我们在提取title 以及 content时, content重复包含了title
                     在实际测试过程, 权重与网页搜索对比, 有较小出入
                     这可能是由于我们使用的jieba分词与网页使用的分词算法不一致造成的
                     不过这个问题在可控范围内: 排序的先后顺序在宏观上是没问题的
                     追加注释: 由于jieba分词的规则, 导致了这里的不确定性; 单纯的权重去重仍旧存在问题
                              不过不确定性毕竟属于极小概率事件, 暂不做调整
                              本质: 算法不一致

                     还有一个Bug: 链接显示重复
                     原因: 当前只是针对权重排序，排序后并未过滤相同url(后面看看怎么解决)
                    */
                    InvertedList &inverted_list = inverted_index[word_pair.first]; // unordered_map的operator[]
                    inverted_list.push_back(std::move(item)); // 将当前节点插入倒排拉链
                }
                return false;
            }
    };
    Index* Index::instance = nullptr;
    std::mutex Index::mtx;
}

#endif