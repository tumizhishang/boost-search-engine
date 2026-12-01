# 模块说明

## 数据流

```
data/input/*.html
      │  parser.cc
      ▼
data/raw_html/raw.txt     每行一条：title \3 content \3 url
      │  http_server.cc 启动时 BuildIndex()
      ▼
正排索引 vector<DocInfo>            doc_id → {title, content, url}
倒排索引 unordered_map<word, list>  word   → [{doc_id, weight}]
      │  GET /s?word=...
      ▼
searcher.hpp: 分词 → 查倒排 → 按 doc_id 去重加权 → 排序 → JSON
```

## 模块职责

### parser.cc — 数据预处理

- `EnumFile()`：`boost::filesystem::recursive_directory_iterator` 递归枚举 `.html` 文件。
- `ParseTitle()`：字符串定位 `<title>...</title>`。
- `ParseContent()`：两态状态机（`LABLE` / `CONTENT`）去标签，`\n` 替换为空格。
- `ParseUrl()`：以固定前缀 `https://www.boost.org/doc/libs/1_78_0/doc/html` + 相对路径拼接。
- `SaveHtml()`：以二进制模式写入，`\3` 作字段分隔符，`\n` 作记录分隔符。

### index.hpp — 索引构建

- `Index` 为懒汉式单例，`GetInstance()` 双重检查加锁。
- `BuildForwardIndex()`：按 `\3` 切分出三段，`doc_id = forward_index.size()`。
- `BuildInvertedIndex()`：对 title、content 分别 `CutForSearch` 分词，转小写后统计词频，
  逐词写入倒排拉链并计算权重。
- 权重公式：`weight = (X-1) * title_cnt + Y * content_cnt`（`X=10`、`Y=1`）。
  因 `content` 已包含 `title` 的文本，故 title 命中按 `X-1` 计，避免重复计入。

### searcher.hpp — 检索

- `InitSearcher()`：取单例并 `BuildIndex()`。
- `Search()`：对查询分词后逐个查倒排拉链，用 `tokens_map` 按 `doc_id` 合并累加权重并去重，
  再按权重降序排序，最后经 jsoncpp `FastWriter` 输出数组，元素含 `title` / `desc` / `url`。
- `GetDesc()`：以命中词首次出现位置为基准，前取 50、后取 100 字符生成摘要；
  匹配时用 `std::search` + `tolower` 实现大小写不敏感。

### util.hpp — 工具

- `FileUtil::ReadFile()`：按行读取并拼接。
- `StringUtil::Split()`：`boost::split` + `token_compress_on`。
- `JiebaUtil`：单例封装 `cppjieba::Jieba`，加载停用词，`CutString()` 分词后过滤停用词。

## 已知问题（待重构时处理）

1. `GetDesc()` 里 `pos`、`finish` 为 `int` 而 `size()` 为 `size_t`，有符号/无符号比较存在隐患（代码中已注释）。
2. 相同 `url` 的文档未去重，检索结果可能出现重复链接。
3. `FileUtil::ReadFile()` 用 `getline` 逐行拼接，丢弃原始换行，可能使相邻文本粘连。
4. `BuildInvertedIndex()` 恒返回 `false`，返回值未被使用。
5. 单例用手写 `mutex.lock()/unlock()`，异常路径下不会释放，建议改 `std::lock_guard`。
6. 停用词过滤为 `vector` 线性 `erase`，大文档下耗时明显。
7. 索引全量驻留内存，语料扩大后需评估内存占用（当前服务器 3.6 GiB）。
8. 采集模块（`data/input` 的来源）尚未入库。
