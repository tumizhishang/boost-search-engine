#include <iostream>
#include <string>
#include <vector>
#include <boost/algorithm/string.hpp>
#include <jsoncpp/json/json.h>


// 不建议使用: strtok

int main()
{
    // // 目前只演示序列化(当前只用这部分)
    // Json::Value root;
    // Json::Value item1;
    // item1["key1"] = "value1-1";
    // item1["key2"] = "value2-1";

    // Json::Value item2;
    // item2["key1"] = "value1";
    // item2["key2"] = "value2";

    // root.append(item1);
    // root.append(item2);
    // // 序列化
    // // Json::StyledWriter writer; // 漂亮格式
    // Json::FastWriter writer; // 紧凑格式
    // std::string s = writer.write(root);
    // std::cout << s << std::endl;



    std::vector<std::string> result;
    std::string target = "aaaaaaaaaaa\3\3\3\3\3\3\3\3bbbbbbbbbbb\3ccccccccc";
    boost::split(result, target, boost::is_any_of("\3"), boost::token_compress_on);

    for(auto &e : result)
    {
        std::cout << e << std::endl;
    }

    return 0;
}