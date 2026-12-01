# 基于正倒排索引的 Boost 整站搜索引擎

面向 Boost 官方文档（当前语料为 1.78）的站内搜索引擎，完成「采集 — 解析 — 索引 — 检索 — 展示」全流程。
不依赖任何第三方检索库，正排 / 倒排索引、查询解析与相关性排序均自行实现。

- 开发环境：Ubuntu 20.04 + g++ 9.4 + CMake/Make
- 依赖：Boost（filesystem、algorithm）、cppjieba（中文分词）、cpp-httplib（HTTP 服务）、jsoncpp（序列化）
- 服务端口：`8081`，检索接口 `GET /s?word=<关键词>`

## 目录结构

```
boost_searcher/
├── Makefile            # 构建入口：parser / debug / http_server
├── parser.cc           # 数据预处理：递归枚举 html → 抽取 title/content/url → 写入 data/raw_html/raw.txt
├── http_server.cc      # HTTP 服务入口，注册 /s 检索路由 + wwwroot 静态文件服务
├── index.hpp           # 索引模块：正排索引（vector）+ 倒排索引（unordered_map），单例
├── searcher.hpp        # 检索模块：分词 → 倒排查找 → 去重/加权 → 排序 → JSON 序列化
├── util.hpp            # 工具模块：文件读取、字符串切分、jieba 单例封装
├── log.hpp             # 简易日志宏 LOG(level, msg)
├── debug.cc            # 调试入口
├── wwwroot/            # 前端页面（index.html 检索页）
├── data/               # 语料与中间数据（不入库）
└── test/               # 前期学习验证代码（不入库第三方副本）
```

## 数据流

```
data/input/*.html  --parser-->  data/raw_html/raw.txt  --http_server 启动时-->  正排+倒排索引(内存)  --/s-->  JSON
```

`raw.txt` 每行一条记录，字段以 `\3`（0x03）分隔：

```
title \3 content \3 url
```

## 构建与运行

```bash
make                 # 生成 parser、debug、http_server
./parser             # 1. 预处理语料，产出 data/raw_html/raw.txt
./http_server        # 2. 启动服务，监听 0.0.0.0:8081
curl "http://127.0.0.1:8081/s?word=thread"   # 3. 验证检索
```

浏览器访问 `http://<host>:8081/` 使用检索页面。

## 相关度

当前权重为经验公式：`weight = (X-1) * title_cnt + Y * content_cnt`，其中 `X=10`、`Y=1`，
即标题命中权重约为正文命中的 9 倍。后续计划替换为 BM25 及标题/新鲜度/重要性加权。

## 文档

- [环境搭建](docs/SETUP.md)
- [开发日志](docs/DEV_LOG.md)
- [模块说明](docs/ARCHITECTURE.md)
