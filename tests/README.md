# 测试说明

## 现在测试会失败，这是正常的

`src/` 里的核心函数目前只是占位实现（返回 `DS_ERR_INVALID_ARG` 或 `NULL`），
所以第一次跑 `ctest` 时大部分测试都会是红的。这不是测试写错了，而是函数还没写。

每实现完一个函数，重新编译再跑测试，对应的检查就会变成 `[PASS]`。
**不要为了让测试变绿去改测试代码或改核心函数的返回值。**

## 构建

```powershell
cmake -S DataStructureProject -B DataStructureProject/build -G "MinGW Makefiles"
cmake --build DataStructureProject/build
```

## 跑测试

跑全部（失败时会打印详细输出）：

```powershell
ctest --test-dir DataStructureProject/build --output-on-failure
```

只跑一个：

```powershell
ctest --test-dir DataStructureProject/build -R test_hash --output-on-failure
```

也可以直接运行可执行文件，看得更清楚：

```powershell
DataStructureProject\build\test_hash.exe
```

## 怎么看结果

每个检查打印一行：

```
[PASS] hash_find(200) 应找到 Song_B
[FAIL] hash_create(8) 应返回非空
test_hash: pass=7 fail=9
```

- `[FAIL]` 后面括号里会给出「实际值」和「期望值」，对着看就知道差在哪。
- 最后一行 `pass=/fail=` 是统计；只要 `fail` 大于 0，进程返回 1，`ctest` 就判定失败。
- 目标是 `fail=0`。

## 测试目标一览

| 目标 | 文件 | 覆盖内容 |
| --- | --- | --- |
| test_common | tests/test_common.c | 错误码文字、SongList 初始化/追加/清空/释放 |
| test_hash | tests/test_hash.c | 哈希表建表、插入、查找、重复拒绝、删表头/中间/表尾 |
| test_trie | tests/test_trie.c | Trie 建树、插入、前缀查询命中与未命中、节点计数 |
| test_heap | tests/test_heap.c | 建堆、push/pop 顺序、heap_top_n 与 full_sort_top_n 一致、n<=0 |
| test_avl | tests/test_avl.c | 建树、插入、精确查找、闭区间升序查询、low>high |
| test_playlist | tests/test_playlist.c | 尾插、指定位置插入、遍历顺序、按编号删除、空表删除 |
| test_history | tests/test_history.c | 压栈、peek、pop 顺序、空栈 pop、size/is_empty |
| test_integration | tests/test_integration.c | 加载 data/sample_songs.csv（50 首）并串一次哈希查找 |

`test_integration` 的 CSV 路径由 CMake 通过 `DS_SAMPLE_CSV` 宏传入绝对路径，
所以从哪个目录运行都不影响。

## 造数工具

```powershell
DataStructureProject\build\gen_songs.exe 1000 12345 build\test_songs.csv
```

生成 `id,title,artist,release_date,duration_sec` 五列的 CSV，同一个 `seed` 结果完全一样，
可以用来压测哈希表、Trie、AVL 和 Top-N。
