# Git 协作规范

> 任务书只建议使用 Git 并保留提交记录；本文档只保留最小分支与提交规范。

最低要求是保留可持续的提交记录与源码归属注释，其余条款为团队自定习惯，不作为验收门槛。

## 一、文档信息

| 项目 | 内容 |
| --- | --- |
| 版本 | v0.1 |
| 日期 | 2026-12-15 |
| 负责人 | M1（组长 / 集成 / AVL-BST） |
| 状态 | 生效 |
| 适用范围 | 6 人团队、10 天周期、纯 C（C11）项目，全程禁用 STL 与第三方数据结构库 |
| 上位文档 | `02-系统架构与接口约定.md`（接口与文件准绳）、`03-团队分工与依赖关系.md`（模块归属准绳） |
| 读者 | M1-M6 全体成员 |

本规范的命令均为 bash 语法，在 Git Bash、WSL 或 Linux/macOS 终端中执行；使用 Windows 原生终端时按本地 shell 习惯调整引号与路径即可。

## 二、仓库与分支模型

### 2.1 分支定义

| 分支 | 定位 | 切出自 | 合并去向 | 生命周期 |
| --- | --- | --- | --- | --- |
| `main` | 可发布，只保存通过阶段验收的版本 | 首个提交 | 由 M1 在阶段节点合入并打 tag | 全周期保留，不删除 |
| `develop` | 日常集成，团队默认开发基线 | `main` | 不合并他处 | 全周期保留，不删除 |
| `dev/<成员>-<模块>` | 个人长期开发与备份分支，作为本人开发依据 | `develop` | `develop` | 保留到答辩结束 |
| `feature/<模块>-<简述>` | 新功能开发（可选） | `dev/*` 或 `develop` | `dev/*` 或 `develop` | 合并后删除 |
| `fix/<模块>-<问题>` | 缺陷修复（可选） | `dev/*` 或 `develop` | `dev/*` 或 `develop` | 合并后删除 |

分支只保留以上五种：`main`、`develop`、`dev/*` 为基本分支，`feature/*`、`fix/*` 为可选任务分支。不设分支保护与审批；`main` 与 `develop` 不删除、不强推（见第八章禁止事项）；`dev/*` 作为个人开发依据保留到答辩结束。若团队觉得任务分支负担过重，只在 `dev/*` 上开发并直接合并到 `develop` 亦可。

### 2.2 分支流向

```mermaid
flowchart LR
  main["main 可发布"]
  develop["develop 集成基线"]
  dev["dev/成员-模块 个人开发"]
  feature["feature/模块-任务（可选）"]
  fix["fix/模块-问题（可选）"]
  develop -->|"切出"| dev
  dev -->|"切出"| feature
  dev -->|"切出"| fix
  feature -->|"合并回个人分支"| dev
  fix -->|"合并回个人分支"| dev
  dev -->|"合并到集成基线"| develop
  develop -->|"第 7 天等阶段节点合并并打 tag"| main
```

## 三、分支命名规则

### 3.1 规则

1. 建议带类型前缀 `dev/`、`feature/`、`fix/`，斜杠后不再出现第二个斜杠。
2. 分支前缀与模块名小写；`dev/` 的成员标识用姓名拼音的 PascalCase，即每个汉字的首个拼音字母大写，如 `LiYiLin`。单词用单个连字符 `-` 连接，只允许字符 `a-z`、`A-Z`、`0-9`、`-`、`/`。
3. 禁止中文、空格、下划线、连续连字符，禁止以连字符结尾。
4. `feature`/`fix` 斜杠后紧跟模块名，再跟简述；`dev` 斜杠后为成员标识与模块，如 `dev/LiYiLin-avl`。总长度 3-40 字符，简述不超过 3 个单词。
5. 一个分支只做一件事，简述能一眼看出改了什么。
6. 模块名取固定清单：`hash`（M2）、`trie`（M3）、`heap`（M4）、`playlist`（M5）、`history`（M6）、`avl`、`common`、`app`、`build`（M1）；`dev` 分支的成员标识用姓名拼音 PascalCase，如 `LiYiLin`、`BaiYiFan`。

### 3.2 合法与非法示例

| 合法示例 | 非法示例 |
| --- | --- |
| `dev/LiYiLin-avl` | `dev/liyilin-avl`（成员标识未大写） |
| `dev/BaiYiFan-hash` | `dev/BaiYiFan_hash`（含下划线） |
| `feature/hash-chaining` | `Feature/Hash`（含大写） |
| `feature/trie-prefix` | `feature/哈希表`（含中文） |
| `feature/avl-rotation` | `feature/trie_prefix`（含下划线） |
| `fix/avl-rotation` | `feature/top n`（含空格） |
| `fix/trie-release` | `hash-chaining`（缺类型前缀）、`feature/trie--prefix`（连续连字符） |

### 3.3 常用命令

```bash
# 每人首次建立个人开发分支（只建一次，保留到答辩）
git switch develop
git pull --rebase origin develop
git switch -c dev/LiYiLin-avl
git push -u origin dev/LiYiLin-avl

# 从个人分支切出任务分支
git switch dev/LiYiLin-avl
git pull --rebase origin dev/LiYiLin-avl
git switch -c feature/avl-rotation

# 同步任务分支并首次推送
git fetch origin
git rebase origin/develop
git push -u origin feature/avl-rotation

# 功能分支合并后清理（dev 分支不删除）
git switch develop
git pull --rebase origin develop
git branch -d feature/avl-rotation
git push origin --delete feature/avl-rotation
```

若采用 squash 合并，本地功能分支会被判定为未合并，改用 `git branch -D feature/avl-rotation` 删除。`dev/*` 分支作为个人开发依据保留到答辩结束，不随功能分支一起删除。

## 四、提交规范

### 4.1 格式

```text
<type>(<scope>): <subject>

<正文：说明动机与影响>

<BREAKING CHANGE: 破坏性变更说明>
```

建议使用 Conventional Commits 格式：`type` 与 `scope` 写全小写英文，冒号后空一格；`subject` 中文或英文均可，不超过 50 字，不以句号结尾，避免「update」「修改一下」之类空泛描述；提交正文尽量说明为什么改、影响谁。影响他人接口、公共类型或构建方式时，建议写 `BREAKING CHANGE:` 并同步 `02`。以下 `type` 与 `scope` 取值表作为参考，不强制每条提交都严格符合格式，保持一致便于检索即可。

### 4.2 type 取值

| type | 含义与典型场景 |
| --- | --- |
| `feat` | 新增功能，如哈希插入与查找、Trie 前缀检索 |
| `fix` | 修复缺陷，如漏节点、越界、重复释放 |
| `docs` | 仅文档改动 |
| `test` | 测试代码或测试数据 |
| `refactor` | 不改变外部行为的重构 |
| `perf` | 性能优化 |
| `chore` | 杂项，如调整 `.gitignore` |
| `build` | 构建与工程配置，如 `CMakeLists.txt` |

### 4.3 scope 取值

| scope | 覆盖文件 | 负责人 |
| --- | --- | --- |
| `hash` | `hash_table.c/.h`、`tests/test_hash.c` | M2 |
| `trie` | `trie.c/.h`、`tests/test_trie.c` | M3 |
| `heap` | `heap.c/.h`、`tests/test_heap.c` | M4 |
| `playlist` | `playlist.c/.h`、`tests/test_playlist.c` | M5 |
| `history` | `history.c/.h` | M6 |
| `avl` | `avl.c/.h` | M1 |
| `app` | `app.c`、`main.c`、`song.c/.h` | M1 |
| `common` | `common.h`、错误码、公共类型 | M1 |
| `build` | `CMakeLists.txt`、编译脚本 | M1 |
| `docs` | `docs/` 下文档 | 各责任人 |

### 4.4 正反示例

| 正例 | 反例 |
| --- | --- |
| `feat(hash): 实现链地址法插入与查找` | `update`（无类型、无范围） |
| `fix(trie): 修复递归释放漏节点` | `修改一下`（空泛、无法追溯） |
| `test(heap): 增加 Top-N 边界用例` | `feat: 很多改动`（缺 scope、范围过大） |
| `docs(plan): 补充分工依赖说明` | `fix(hash): 修复 bug 并重构整个项目。`（多主题混提、句号结尾） |

### 4.5 提交粒度

1. 一个逻辑变更一次提交，可独立编译、可独立回滚。
2. 禁止把格式化、重命名、重构与新功能混在同一次提交。
3. 建议按需提交，不强制频率与时间点；避免最后一天集中提交。
4. 提交前用 `git diff --staged` 自查，不夹带他人文件与构建产物。

```bash
git add include/hash_table.h src/hash_table.c tests/test_hash.c
git commit -m "feat(hash): 实现链地址法插入与查找" \
           -m "动机：F1 需要平均 O(1) 的按编号检索。" \
           -m "影响：新增 hash_table.h 接口，未改动公共类型。"
```

## 五、提交前同步

同步只保留一条最小要求：提交前先 `git pull --rebase origin develop`，在本人分支上再 `git rebase origin/develop`。

规则：

1. 推送前先执行 `git pull --rebase origin develop`，有冲突须解决、重新编译并通过相关测试。
2. 半成品不直接进 `develop`，只推自己的 `dev/*`、`feature/*` 或 `fix/*` 分支。
3. 未完成的试验代码不留工作区过夜，用 `git stash` 暂存或提交到本人分支。

## 六、冲突预防

### 6.1 文件边界

| 成员 | 负责文件 |
| --- | --- |
| M1 | `include/common.h`、`include/song.h`、`include/app.h`、`include/avl.h`、`src/common.c`、`src/song.c`、`src/avl.c`、`src/app.c`、`src/main.c`、`tests/test_avl.c`、`CMakeLists.txt` |
| M2 | `include/hash_table.h`、`src/hash_table.c`、`tests/test_hash.c` |
| M3 | `include/trie.h`、`src/trie.c`、`tests/test_trie.c` |
| M4 | `include/heap.h`、`src/heap.c`、`tests/test_heap.c` |
| M5 | `include/playlist.h`、`src/playlist.c`、`tests/test_playlist.c` |
| M6 | `include/history.h`、`src/history.c`、`tests/test_history.c`、`tests/test_common.c`、`tests/test_integration.c`、`tools/gen_songs.c`、`tools/perf_bench.c` |

### 6.2 共享文件

共享文件为 `common.h`、`song.h`、`CMakeLists.txt`、`docs/*`，其中前三者由 M1 维护、`docs/*` 由各文档责任人维护。改动共享文件先群内说明改动点与影响模块即可；涉及 `Song` 字段或错误码枚举时再取得受影响模块负责人确认；新增源文件或测试目标前先说明。未作说明就改共享文件的，合并后在群内补充说明即可。

### 6.3 接口基线与日常预防

1. 公共接口第 2 天确定基线，`common.h`、`song.h` 与六个模块头文件是全员共同准绳，签名改动需按下列流程同步。
2. 确需变更时先在 `02` 的接口变更记录表登记时间、内容、影响模块，通知全员，再改代码。
3. 变更方同步修改所有调用点，不得把编译失败留到集成阶段。

此外，建议按需同步，分支尽量短、提交尽量小；避免两人长时间并行改同一文件，必要时按函数划清边界并当面说明。

## 七、冲突解决流程

### 7.1 步骤

1. 执行 `git fetch origin` 与 `git pull --rebase origin develop`，让冲突在本人分支暴露。
2. `git status` 列出冲突文件，逐个搜索 `<<<<<<<`、`=======`、`>>>>>>>`。
3. 逐文件分析双方逻辑，保留双方正确部分，手工合并成一个正确版本。
4. 严禁直接取 ours 或 theirs 了事，严禁删除对方逻辑快速通过冲突。
5. 解决后重新编译、跑相关模块测试、确认接口未被破坏。
6. `git add` 已解决文件，执行 `git rebase --continue` 继续变基。
7. 推送时使用 `--force-with-lease`（仅限本人分支），并通知对方复核。
8. 冲突涉及接口或共享类型时，应同步更新 `02` 的接口变更记录并通知全员。

```bash
git switch feature/hash-chaining
git fetch origin
git rebase origin/develop
git status                     # 查看冲突文件
git add src/hash_table.c       # 解决完成后标记为已解决
git rebase --continue
git rebase --abort             # 需要推倒重来时使用
git push --force-with-lease origin feature/hash-chaining
```

### 7.2 解决后复测

| 序号 | 复测项 | 通过标准 |
| --- | --- | --- |
| 1 | 全量编译 | 无错误；警告尽量清零，集成前处理完 |
| 2 | 本人模块测试 | 全部用例 PASS |
| 3 | 对方模块测试 | 至少编译通过并能跑通入口用例 |
| 4 | 接口一致性 | 与 `02` 一致，无重复定义 |
| 5 | 冲突标记 | 全仓库无残留 `<<<<<<<`、`>>>>>>>` |
| 6 | 复核确认 | 已在群内通知对方即可，不强制等待回复 |

## 八、禁止事项

| 序号 | 禁止行为 | 原因与正确做法 |
| --- | --- | --- |
| 1 | 对 `main` 直接 push，或对 `main`、`develop` 强推 | 覆盖他人提交、绕过发布控制；`main` 只经发布流程更新，强推仅限本人分支并用 `--force-with-lease` |
| 2 | 提交密码、token、密钥 | 泄露凭据；用本地环境变量，不写入仓库 |
| 3 | 提交 `build/`、`*.exe`、`*.o`、大体积 CSV、`results/` | 仓库膨胀；由 `.gitignore` 排除，数据用工具生成 |

其余（提交粒度、共享文件先通知、分支长度等）均为建议做法，不作为禁止条款。

## 九、标签与版本

| 标签 | 时间 | 内容 |
| --- | --- | --- |
| `v0.1` | 第 2 天 | 仓库骨架、公共类型、接口卡，各模块空实现可编译 |
| `v1.0` | 第 7 天 | 七项功能集成完毕，系统可运行 |
| `v1.1` | 第 8 天 | 性能优化与三档曲线完成 |
| `v1.2` | 第 9 天（可选） | 报告版，补齐文档与工具输出 |

tag 是固定指向某个提交的版本基线，适合作为“开发依据”；`dev/*` 分支是持续移动的个人开发线，保留到答辩结束。日常在 `dev/*` 分支提交，阶段成果打 tag，二者配合使用。

```bash
git switch main
git pull --rebase origin main
git tag -a v1.0 -m "v1.0 集成版：F1-F7 可运行，三档数据可生成"
git push origin v1.0
git push origin --tags   # 一次性推送全部标签
git tag -n              # 查看标签与说明
```

建议使用 annotated tag；轻量标签仅作临时标记，不作为发布基线。发布说明包含：本次实现的功能清单、已知问题与限制、测试规模（1 千 / 1 万 / 10 万）与主要负责人，写在 tag 信息或平台 release 页面，不另建文档。

## 十、代码归属注释

```c
// 【本人自研实现，禁止调包】负责人：白意帆 学号：036254127
```

1. 位置固定在文件首行（`#include` 之前），不得写在函数内部或文件末尾；姓名与学号已确定，按分工表填写（以上示例为 M2 的 `hash_table.c`），其他未确定信息写「【待填写】」，禁止编造。
2. 单人负责文件由该模块负责人署名：`hash_table.c` 归 M2 白意帆、`trie.c` 归 M3 王傲寒、`heap.c` 归 M4 黎微微、`playlist.c` 归 M5 马铭彗、`history.c` 归 M6 黄红艳、`avl.c` 归 M1 利亿林；`tests/test_*.c` 由对应模块负责人标注。
3. 多人协作文件以核心结构负责人为准；集成与公共文件 `app.c`、`main.c`、`song.c`、`common.h` 由 M1 标注，`tools/` 下工具由 M6 标注。

## 十一、.gitignore 建议

```gitignore
build/
cmake-build-*/
*.exe
*.o
*.obj
*.pdb
*.a
*.lib
.vs/
.idea/
.vscode/*
!.vscode/settings.json
data/*.csv
!data/sample_songs.csv
results/
*.log
*.tmp
```

说明：`data/sample_songs.csv` 是共用小样例，需入库，其余 CSV 由 `tools/gen_songs.c` 生成；`results/` 只留本地，报告只提交汇总后的曲线图片与数据表；报告与 PPT 等二进制大文件通过群文件或共享目录分发，仓库只保留 Markdown 与源码；新增忽略规则先群内说明，不各自维护不同规则。

## 十二、远程仓库初始化

由 M1 在第 1 天完成，其他成员不重复建仓。

1. 创建私有仓库，仓库名建议 `music-playlist-ds`，默认分支 `main`。
2. 邀请 M2-M6 为 collaborator，成员可推送本人分支与 `develop`。
3. 不设分支保护与审批；只约定 `main` 由 M1 在阶段节点更新，成员不直接推送、不强推 `main` 与 `develop`。
4. 初始提交包含 `.gitignore`、`README.md`、`docs/` 骨架；推送后建立 `develop` 并打 `v0.1`。

```bash
git init
git add .gitignore README.md docs
git commit -m "chore(build): 初始化仓库骨架与忽略规则"
git branch -M main
git remote add origin 【待填写】
git push -u origin main
git switch -c develop
git push -u origin develop
git tag -a v0.1 -m "v0.1 仓库骨架与接口卡"
git push origin v0.1
```

## 十三、常见问题与处理

| 问题 | 处理步骤 |
| --- | --- |
| 忘记拉取就提交 | 先 `git stash`，再 `git pull --rebase origin develop`，然后 `git stash pop` 解决冲突后重新提交 |
| 推错分支 | 在正确分支 `cherry-pick` 该提交，错误分支 `git reset --hard HEAD~1` 撤回未推送提交；已推送时由 M1 确认后 revert |
| 提交了构建产物 | 执行 `git rm -r --cached build/`，确认 `.gitignore` 已覆盖，提交 `chore(build): 移除构建产物跟踪` |
| 误改他人文件 | 立即 `git restore <文件>` 还原；已提交则 revert 并在群内说明 |
| rebase 冲突反复 | 缩小改动范围，先合并稳定部分，再重新切分支继续，不反复 abort 重试同一大改 |
| 改动过大 | 按「接口、实现、测试」或子功能拆成多次提交，便于回滚与排查；拆不动也可一次提交，不作为门槛 |

## 十四、待确认项

| 序号 | 待确认项 | 说明 | 当前值 |
| --- | --- | --- | --- |
| 1 | 远程仓库平台 | GitHub、Gitee 或校内 GitLab，影响仓库地址与标签管理入口 | 【待填写】 |
| 2 | 远程仓库地址 | HTTPS 或 SSH 地址，用于 `git remote add origin` | 【待填写】 |
| 3 | 成员账号 | 六名成员的平台用户名，用于邀请 collaborator | 【待填写】 |
