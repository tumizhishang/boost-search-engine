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

---

## 2026-12-01 适配 Ubuntu 26.04 并优化建索引耗时

**背景**：服务器重装为 Ubuntu 26.04 LTS（gcc 15.2 / Boost 1.90 / jsoncpp 1.9.6），
数据从备份还原后首次编译运行，暴露两个问题。

### 1. 编译失败：找不到 -lboost_system

`boost::system` 自 Boost 1.69 起即为 header-only，1.90 不再提供 `libboost_system.so`。
`Makefile` 中 parser 的链接参数去掉 `-lboost_system`，仅保留 `-lboost_filesystem`。
属于环境适配，不涉及逻辑。

### 2. 建索引耗时约 110 分钟：停用词过滤是 O(n²)

**现象**：`./http_server` 启动后进程 100% CPU、长时间不监听 8081，日志停在第 1 行。

**定位过程**：gdb attach 抓栈，落在 `ns_util::JiebaUtil::CutStringHelper` →
`std::vector::erase`；再用探针程序实测单篇耗时：

| 正文大小 | 分词词数 | CutForSearch | 停用词过滤 |
|---|---|---|---|
| 8.6 KB | 3992 | 12 ms | 676 ms |
| 49 KB | 18215 | 156 ms | 13.2 s |

**根因**：过滤循环用 `iter = out->erase(iter)` 逐个删除，`vector::erase` 每次都要把
其后所有元素前移，整体 O(n²)。语料中 38 篇超过 50 KB、最大 399 KB，按实测速率
全量建索引约 110 分钟。

**修改**：改为 `std::remove_if` 一次压缩搬移，复杂度 O(n)。

```cpp
out->erase(std::remove_if(out->begin(), out->end(),
    [this](const std::string &word) {
        return stop_words.find(word) != stop_words.end();
    }),
    out->end());
```

**等价性验证**：另写对照程序，对同一批文档分别跑旧实现与新实现，逐元素比较结果向量，
7 篇文档（含 49 KB 大文档）**0 处差异**——删除集合与剩余词顺序完全一致。

**效果**：全量 8141 篇建索引 110 分钟 → **36 秒**；检索接口 419 条结果返回耗时 26 ms。

**验证**：`/s?word=thread` 返回 419 条，前三条为 Synchronization / Thread Management /
History；`/s?word=smart pointer` 返回 469 条；缺少参数时返回"必须要有搜索关键字"；
静态页 `/` 返回 200。
