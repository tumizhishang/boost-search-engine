# 开发日志

记录每次实质性改动：做了什么、为什么、结果如何。新记录写在本节下方（倒序，最新在上）。

---

## 2026-12-01 基线导入与仓库初始化

**背景**：项目源码此前仅存在于云服务器 `/home/wgl/projects/boost_searcher`，无版本管理。

**本次操作**

1. 建立 Git 仓库，首次提交纳入源码：`parser.cc`、`http_server.cc`、`debug.cc`、
   `index.hpp`、`searcher.hpp`、`util.hpp`、`log.hpp`、`Makefile`、`wwwroot/`。
2. 新增 `.gitignore`，排除构建产物、运行时日志、第三方源码副本、
   语料 `data/`（125 MB）与 Boost 源码 `boost_1_78_0/`（850 MB）。
3. 补写文档：`README.md`、`docs/SETUP.md`、`docs/ARCHITECTURE.md`、本日志。

**环境确认**（服务器 `tumi`，Ubuntu 20.04，4 核 / 3.6 GiB / 40 G 磁盘已用 75%）

| 项 | 结论 |
|---|---|
| g++ 9.4 | 可用 |
| 系统 Boost 1.71 + `libboost-all-dev` | 可用 |
| `libjsoncpp-dev` 1.7.4 | 已安装 |
| cppjieba / cpp-httplib | 位于 `projects/thirdparty`，经软链接引用 |
| Boost 1.92 文档 | **尚未采集**，当前语料仍为 1.78 |
| 服务端口 8081 | 空闲（3000 属其他项目容器，不可占用） |

**待办**

- [ ] 跑通现有原型：`make` → `./parser` → `./http_server` → 验证 `/s`
- [ ] 语料升级至 Boost 1.92
- [ ] 正文抽取与双索引结构完善
- [ ] BM25 相关度模型替换经验权重公式
- [ ] 标题 / 新鲜度 / 重要性加权
- [ ] 标注查询集与基线对比评测
