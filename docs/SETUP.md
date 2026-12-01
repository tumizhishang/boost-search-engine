# 环境搭建

目标环境：Ubuntu 26.04 LTS / g++ 15.2（2026-12 起；此前为 20.04 / g++ 9.4）。

## 1. 系统依赖

```bash
sudo apt-get update
sudo apt-get install -y build-essential libboost-all-dev libjsoncpp-dev git
```

| 依赖 | 用途 | 当前服务器版本 |
|---|---|---|
| boost (filesystem / algorithm) | 目录递归遍历、字符串处理 | 系统 1.90（`libboost-all-dev`） |
| cppjieba | 中文分词 + 停用词过滤 | `projects/thirdparty/cppjieba` |
| cpp-httplib | HTTP 服务端 | `projects/thirdparty/cpp-httplib-v0.7.15` |
| jsoncpp | 检索结果 JSON 序列化 | `libjsoncpp-dev` 1.9.6 |

> **Boost 1.69+ 注意**：`boost::system` 已改为 header-only，1.90 不再提供 `libboost_system.so`，
> 链接时只需 `-lboost_filesystem`。Makefile 已按此调整。

## 2. 第三方源码与符号链接

仓库不收录第三方副本、语料与 Boost 源码，克隆后需先建立软链接（Makefile 依赖当前工作目录解析头文件）：

```bash
cd boost_searcher
ln -s /home/wgl/projects/thirdparty/cppjieba/include/cppjieba/  cppjieba
ln -s /home/wgl/projects/thirdparty/cppjieba/dict/             dict
ln -s /home/wgl/projects/thirdparty/cpp-httplib-v0.7.15        cpp-httplib
```

`test/` 下的 `dict`、`inc` 链接同理，仅调试用。

> 程序以相对路径 `./dict/...` 读取 jieba 词库，**必须在项目根目录下启动** `./parser` 与 `./http_server`。

## 3. 语料

`data/input/` 为 Boost 1.78 文档的离线 html 快照（125 MB，8548 个文件），不在仓库内。
该目录由采集脚本获取，目前采集代码未入库；重新拉取时需遵守 `robots.txt` 并限速。

`data/raw_html/raw.txt` 是 `./parser` 的产物，同样不在仓库内（可随时重建）。

## 4. 构建与运行

```bash
make            # parser / debug / http_server
./parser        # 生成 data/raw_html/raw.txt
./http_server   # 监听 0.0.0.0:8081
```

## 5. 端口

服务固定使用 `8081`（见 `http_server.cc`）。服务器上 `3000` 已被其他项目的 docker 容器占用，勿混用。
如需公网访问，须在云主机安全组放行 `8081`。
