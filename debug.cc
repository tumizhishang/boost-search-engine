#include "searcher.hpp"
#include <iostream>
#include <string>


const std::string input = "data/raw_html/raw.txt";

int main()
{
    // for test
    ns_searcher::Searcher *search = new ns_searcher::Searcher(); //
    search->InitSearcher(input); //

    std::string query;
    std::string json_string;
    char buffer[1024];
    while(true)
    {
        std::cout << "Please Enter You Search Query: ";
        // std::cin >> query; // 问题: cin读取到空格结束，会导致一行词多轮搜索, 不符合预期
        fgets(buffer, sizeof(buffer) - 1, stdin);
        buffer[strlen(buffer) - 1] = 0; //
        query = buffer;
        search->Search(query, &json_string); // 
        std::cout << json_string << std::endl;
        
    }
    return 0;
}

