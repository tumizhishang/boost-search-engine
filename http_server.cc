#include <string>
#include "searcher.hpp"
#include "cpp-httplib/httplib.h"

const std::string input = "data/raw_html/raw.txt"; // 生数据位置
const std::string root_path = "./wwwroot"; // 网页根目录

int main()
{
    // 1.索引html文件
    ns_searcher::Searcher search;
    search.InitSearcher(input);

    // 2. 提供HTTP服务
    httplib::Server svr; // 服务端对象
    /*
     把 HTTP 服务器变成一个“静态文件服务器”
     让浏览器可以直接通过 URL 访问你磁盘上的文件
     注: 只有当svr.Get没有匹配到任何路由时, 才会尝试走 base_dir  二者不冲突
    */

    svr.set_base_dir(root_path.c_str()); // set_base_dir 将HTTP服务器变成一个“静态文件服务器”, 让浏览器可以直接通过 URL 访问磁盘上的文件
    /*
    与svr.Get的关系
     set_base_dir 是兜底规则
     只有当没有匹配到任何路由时, 才会尝试走base_dir
    */
    svr.Get("/s", [&search](const httplib::Request &req, httplib::Response &rsp){ // 注册 GET 路由
        if(!req.has_param("word")) // has_param 检查请求参数是否存在
        {
            rsp.set_content("必须要有搜索关键字", "text/plain; charset=utf-8"); // set_content 设置 HTTP 响应体 + Content-Type
            return;
        }
        std::string word = req.get_param_value("word"); // get_param_value 获取参数对应的字符串
        // std::cout << "用户正在搜索: " << word << std::endl;
        LOG(NORMAL, "用户正在搜索: " + word);

        std::string json_string;
        search.Search(word, &json_string);
        rsp.set_content(json_string, "application/json"); // application/json JSON数据(不包含中文)
    });

    LOG(NORMAL, "服务器启动成功...");
    svr.listen("0.0.0.0", 8081); // 启动监听:  0.0.0.0 监听所有网卡地址(公/内网/本机) 8081 端口号

    return 0;
}