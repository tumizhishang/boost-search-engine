#pragma once
#include "index.hpp"
#include "util.hpp"
#include <algorithm>
#include <jsoncpp/json/json.h>


namespace ns_searcher
{
    // 打印倒排拉链节点
    struct InvertedElemPrint
    {
        uint64_t doc_id;
        int weight;
        std::vector<std::string> words;
        //
        InvertedElemPrint():doc_id(0), weight(0){}
    };

    class Searcher
    {
    private:
        ns_index::Index *index; // 提供给系统查找的索引(需要设置为单例)
    public:
        Searcher(){};
        ~Searcher(){};
    public:
        // 初始化查找
        void InitSearcher(const std::string &input)
        {
            // 1 创建/获取index对象
            index = ns_index::Index::GetInstance();
            // std::cout << "获取index单例成功..." << std::endl;
            LOG(NORMAL, "获取index单例成功...");
            // 2 根据index对象建立索引
            index->BuildIndex(input);
            // std::cout << "创建正排和倒排索引成功..." << std::endl;
            LOG(NORMAL, "创建正排和倒排索引成功...");
        }

        // 用户查找
        void Search(const std::string &query, std::string *json_string)
        {
            // 1 分词: 将query进行分词
            std::vector<std::string> words;
            ns_util::JiebaUtil::CutString(query, &words);
            
            // 2 查找: 对分词后的每个'词', 进行index查找
            // ns_index::InvertedList inverted_list_all; // 保存所有匹配的倒排元素
            // 适应去重后的倒排拉链
            std::vector<InvertedElemPrint> inverted_list_all;

            std::unordered_map<uint64_t, InvertedElemPrint> tokens_map; // 存储重复节点，用于去重

            for(std::string word : words)
            {
                boost::to_lower(word);
                ns_index::InvertedList *inverted_list = index->GetInvertedIndex(word); // 获取对应word的倒排拉链
                if(nullptr == inverted_list) continue; // 当前word词库中没有, 继续匹配下一个word

                // 问题: 分词后有多个word, 其中一些word都映射到了同一个文档id, 造成存储冗余
                // inverted_list_all.insert(inverted_list_all.end(), inverted_list->begin(), inverted_list->end()); //
                // (1): 去重
                for(const auto& elem : *inverted_list)
                {
                    auto &item = tokens_map[elem.doc_id];
                    item.doc_id = elem.doc_id;          // []新增时更新doc_id(若存在，该语句冗余)
                    item.weight += elem.weight;         // 累加权值
                    item.words.push_back(elem.word);    // 插入搜索词
                }
            }

            // (2): 保存去重后节点
            for(const auto& item : tokens_map)
            {
                inverted_list_all.push_back(std::move(item.second));
            }

            // 3 排序: 根据相关性合并排序
            /*
                std::sort(inverted_list_all.begin(), inverted_list_all.end(),           \
                [](const ns_index::InvertedElem &e1, const ns_index::InvertedElem &e2){ \
                    return e1.weight > e2.weight;                                       \
                }); // 严格弱序
            */
           // 适应去重后
            std::sort(inverted_list_all.begin(), inverted_list_all.end(),           \
            [](const InvertedElemPrint &e1, const InvertedElemPrint &e2){ \
                return e1.weight > e2.weight;                                       \
            }); // 严格弱序

            // 4 构建: 根据排序结构，构建json串(通过jsoncpp完成序列化: 数据结构 -> 字节流)
            Json::Value root; // 保存所有json串
            for(auto &item : inverted_list_all)
            {
                ns_index::DocInfo *doc = index->GetForwardIndex(item.doc_id);
                if(nullptr == doc) continue; // 如果没有索引到正排(几乎不可能发生), 继续索引下一个doc_id

                Json::Value elem;
                elem["title"] = doc->title;
                elem["desc"] = GetDesc(doc->content, item.words[0]); // 问题: 网页搜索时只会显示摘要信息, 而不是所有信息; 后续调整
                elem["url"] = doc->url;

                // for debug
                // elem["id"] = (int)item.doc_id; // 
                // elem["weight"] = Json::UInt64(item.weight); // 显式类型边界, 否则会报ambiguous: bool double Int UInt Int64 UInt64

                root.append(elem);
            }
            // Json::StyledWriter writer; // 漂亮模式
            Json::FastWriter writer; // 简单模式
            *json_string = writer.write(root); // 序列化并返回给json_string
        }

        // 摘要包含word的部分信息, 用于显示在搜索栏
        std::string GetDesc(const std::string &html_content, const std::string &word)
        {
            /*
             基本思路:
             遍历word在html_content的首次出现位置, 
             然后向前延申50字节(少于则从begin开始)
             向后延申100字节(少于则直到end)
            */
           const int prev_step = 50;
           const int next_step = 100;
           // 1 找到word首次出现位置
           /*
            Bug1: html_content为原始html内容, 有大小写之分; word统一被转为小写 : find大小写敏感
            解决: search 与 distance 接口
           */
            auto iter = std::search(html_content.begin(), html_content.end(), word.begin(), word.end(), [](char a, char b){
                return std::tolower(a) == std::tolower(b);  // 判断元素匹配
                });
            if(iter == html_content.end()) return "None1"; // 几乎不可能发生
            int pos = std::distance(html_content.begin(), iter); // 计算word的绝对位置

            // 2 定位start finish
            int start = 0; // 默认begin(content首位置)
            int finish = html_content.size() - 1; // 默认end(content末位置)
            /*
                Bug2: 无符号整型比较存在坑: 负数会被转化为极大的正整数, 导致返回None2
            */
            if(pos > start + prev_step) start = pos - prev_step;
            if(pos < finish - next_step) finish = pos + next_step; 

            // 3 截取字串
            if(start >= finish) return "None2";
            std::string desc = html_content.substr(start, finish - start);
            return desc += "..."; 
        }
    };
}