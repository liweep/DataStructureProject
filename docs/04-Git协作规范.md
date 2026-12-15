# Git 协作规范

> 以下流程按 6 人学生团队规模适度简化；任务书未要求的部分作为建议，不作为验收硬门槛。

## 一、文档信息

| 项目 | 内容 |
| --- | --- |
| 版本 | v0.1 |
| 日期 | 2026-12-15 |
| 负责人 | M1（组长 / 集成 / AVL-BST） |
| 状态 | 待评审 |
| 适用范围 | 6 人团队、10 天周期、纯 C（C11）项目，全程禁用 STL 与第三方数据结构库 |
| 上位文档 | `02-系统架构与接口约定.md`（接口与文件准绳）、`03-团队分工与依赖关系.md`（模块归属准绳） |
| 读者 | M1-M6 全体成员 |

本规范的命令均为 bash 语法，在 Git Bash、WSL 或 Linux/macOS 终端中执行；使用 Windows 原生终端时按本地 shell 习惯调整引号与路径即可。

## 二、仓库与分支模型

### 2.1 分支定义

| 分支 | 定位 | 切出自 | 合并去向 | 生命周期 | 谁能合并 | 删除时机 |
| --- | --- | --- | --- | --- | --- | --- |
| `main` | 可发布，只保存通过阶段验收的版本 | 首个提交 | 不接收日常分支 | 全周期保留 | 仅 M1 | 不删除 |
| `develop` | 日常集成，团队默认开发基线 | `main` | 不合并他处 | 全周期保留 | 成员可推送本人模块文件，共享文件经评审 | 不删除 |
| `dev/<成员>-<模块>` | 个人长期开发与备份分支，作为本人开发依据 | `develop` | `develop` | 全周期保留，答辩结束后归档 | 本人 | 项目结束前不删除 |
| `feature/<模块>-<简述>` | 新功能开发 | `dev/*` 或 `develop` | `dev/*` 或 `develop` | 建议 3 天内，最长 5 天 | 作者自测后可自合并 | 合并当天 |
| `fix/<模块>-<问题>` | 缺陷修复 | `dev/*` 或 `develop` | `dev/*` 或 `develop` | 建议 1 天内 | 同上 | 合并当天 |
| `docs/<主题>` | 文档新增与修订 | `develop` | `develop` | 建议 2 天内 | 同上 | 合并当天 |
| `release/<版本>` | 发布节点，只做缺陷修复与版本调整 | `develop` | `main` | 建议 1 天，仅存在于发布窗口 | 仅 M1 | 合入 `main` 并打标签后 |

建议启用分支保护，至少保证 `main` 不被误推；`main` 与 `develop` 禁止删除、禁止强制推送；`dev/*` 作为个人开发依据保留到答辩结束，`feature/*`、`fix/*`、`docs/*` 合并后删除，`release/*` 合并 `main` 并打 tag 后删除。表中「生命周期」为建议值，不作为合并门槛。

### 2.2 分支流向

```mermaid
flowchart LR
  main["main 可发布"]
  develop["develop 集成基线"]
  dev["dev/成员-模块 个人开发"]
  feature["feature/模块-任务"]
  fix["fix/模块-问题"]
  release["release/版本"]
  develop -->|"切出"| dev
  dev -->|"切出"| feature
  dev -->|"切出"| fix
  feature -->|"合并回个人分支"| dev
  fix -->|"合并回个人分支"| dev
  dev -->|"PR/合并到集成基线（共享文件需 1 人评审）"| develop
  develop -->|"第 7 天切出"| release
  release -->|"PR + Merge commit + 打 tag"| main
```

## 三、分支命名规则

### 3.1 规则

1. 建议带类型前缀 `dev/`、`feature/`、`fix/`、`docs/`、`release/`，斜杠后不再出现第二个斜杠。
2. 分支前缀与模块名小写；`dev/` 的成员标识用姓名拼音的 PascalCase，即每个汉字的首个拼音字母大写，如 `LiYiLin`。单词用单个连字符 `-` 连接，只允许字符 `a-z`、`A-Z`、`0-9`、`-`、`/`。
3. 禁止中文、空格、下划线、连续连字符，禁止以连字符结尾；仅 `release/<版本>` 允许版本号中的点号。
4. `feature`/`fix`/`docs`/`release` 斜杠后紧跟模块名，再跟简述；`dev` 斜杠后为成员标识与模块，如 `dev/LiYiLin-avl`。总长度 3-40 字符，简述不超过 3 个单词。
5. 一个分支只做一件事，简述能一眼看出改了什么。
6. 模块名取固定清单：`hash`（M2）、`trie`（M3）、`heap`（M4）、`playlist`（M5）、`history`（M6）、`avl`、`common`、`app`、`build`（M1）、`docs`（各责任人）；`dev` 分支的成员标识用姓名拼音 PascalCase，如 `LiYiLin`、`BaiYiFan`。

### 3.2 合法与非法示例

| 合法示例 | 非法示例 |
| --- | --- |
| `dev/LiYiLin-avl` | `dev/liyilin-avl`（成员标识未大写） |
| `dev/BaiYiFan-hash` | `dev/BaiYiFan_hash`（含下划线） |
| `feature/hash-chaining` | `Feature/Hash`（含大写） |
| `feature/trie-prefix` | `feature/哈希表`（含中文） |
| `feature/avl-rotation` | `feature/trie_prefix`（含下划线） |
| `fix/avl-rotation` | `feature/top n`（含空格） |
| `docs/team-plan` | `hash-chaining`（缺类型前缀）、`feature/trie--prefix`（连续连字符） |
| `release/v1.0` | `feature/trie/release`（出现两个斜杠） |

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

# 每日同步任务分支并首次推送
git fetch origin
git rebase origin/develop
git push -u origin feature/avl-rotation

# PR 合并后清理功能分支（dev 分支不删除）
git switch develop
git pull --rebase origin develop
git branch -d feature/avl-rotation
git push origin --delete feature/avl-rotation
```

Squash 合并后本地功能分支会被判定为未合并，确认 PR 已合入后改用 `git branch -D feature/avl-rotation` 删除。`dev/*` 分支作为个人开发依据保留到答辩结束，不随功能分支一起删除。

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
3. 每个工作日或隔日有提交即可，不强制时间点；避免最后一天集中提交。
4. 提交前用 `git diff --staged` 自查，不夹带他人文件与构建产物。

```bash
git add include/hash_table.h src/hash_table.c tests/test_hash.c
git commit -m "feat(hash): 实现链地址法插入与查找" \
           -m "动机：F1 需要平均 O(1) 的按编号检索。" \
           -m "影响：新增 hash_table.h 接口，未改动公共类型。"
```

## 五、每日同步与推送

| 时机 | 动作 | 要求 |
| --- | --- | --- |
| 开工时（不强制时间点） | 同步 `develop` 并 rebase 本人分支 | 先 `git pull --rebase origin develop`，再在本人分支 `git rebase origin/develop` |
| 每个工作日或隔日 | 至少一次提交推送 | 让组员看到进度，不长期本地积压，不强制具体时间点 |
| 收工前（可选） | 推送并更新 PR | 写明当前进度、待办与阻塞 |

规则：

1. 推送前应先执行 `git pull --rebase origin develop`，有冲突须解决、重新编译并通过相关测试。
2. 半成品不直接进入 `develop`，只推自己的 `dev/*`、`feature/*` 或 `fix/*` 分支。
3. 连续多日无提交视为进度风险，由 M1 在早会确认原因。
4. 未完成的试验代码不留工作区过夜，用 `git stash` 暂存或提交到本人分支。

## 六、PR 流程

### 6.1 步骤

1. 个人模块文件（`hash_table.c/.h`、`trie.c/.h`、`heap.c/.h`、`playlist.c/.h`、`history.c/.h`、`avl.c/.h` 及对应测试）本地编译与自测通过后，可直接推送到 `develop`，不强制每个改动都开 PR。
2. 共享文件、公共头文件（`common.h`、`song.h`、`app.h`）、接口变更与构建脚本（`CMakeLists.txt`）仍走 PR，至少 1 人评审。
3. 需要开 PR 时，标题建议与提交规范一致，例如 `feat(hash): 实现链地址法插入与查找`，一个 PR 只含一个主题。
4. 描述建议按 6.2 填写，写清改动内容、影响文件、测试方式与结果即可，不因个别缺项退回。
5. 指定至少 1 名评审人，优先按 6.3 的交叉评审对象。
6. 评审意见在同一分支继续提交推送，PR 自动更新。
7. 合并：允许自测后自合并个人模块 PR；共享文件 PR 至少 1 人评审；合并后删除远程与本地分支并告知相关成员。

### 6.2 描述建议项

PR 描述建议写全六项：改动内容（3 条以内要点，说明做了什么与为什么做）；影响文件（逐个列出路径并标注是否属于共享文件）；测试方式（可复制的编译与运行命令）；测试结果（PASS/FAIL 统计，尽量避免只写「测试通过」）；截图或命令输出（交互类附截图，性能类附命令输出）；关联任务与成员（`tasks.md` 任务号、`03` 分工条目、负责人、评审人）。

### 6.3 评审人安排

评审人优先交叉：M1 与 M6 互为评审（公共层、集成与测试工具），M2 与 M3 互为评审（哈希与 Trie），M4 与 M5 互为评审（堆与链表），也可按实际情况轮换。评审人无法处理时由 M1 协调或指定替补。

### 6.4 合并策略

| 源分支 | 目标分支 | 合并方式 | 结果要求 |
| --- | --- | --- | --- |
| `dev/*` | `develop` | PR + Squash（建议） | 个人分支保留完整提交历史；合并后不删除 `dev` 分支 |
| `feature/*`、`fix/*`、`docs/*` | `dev/*` 或 `develop` | Squash merge（建议） | 一个 PR 压成一个提交；也可用普通合并 |
| `release/<版本>` | `main` | Merge commit | 保留发布节点，随后打 annotated tag |

合并方式为建议，不作为门槛。合并后：`feature/*`、`fix/*`、`docs/*` 删除远程与本地分支；`dev/*` 保留到答辩结束；群内报告合并结果与 PR 链接（如开了 PR）；其他人择机 `git pull --rebase origin develop` 同步。

### 6.5 PR 模板

```markdown
## 改动内容
- 本 PR 解决的单一问题：

## 影响文件
- 文件路径列表；是否涉及共享文件（`common.h`、`song.h`、`CMakeLists.txt`、`docs/*`）：是 / 否

## 测试方式
- 编译：`cmake -S . -B build && cmake --build build`
- 运行：`./build/test_hash`

## 测试结果
- 用例总数 / 通过数 / 失败数：

## 截图或命令输出
- 粘贴关键输出或图片链接

## 关联任务与成员
- 任务：`tasks.md` 的 Task 编号；负责人：M2 白意帆；评审人：M3 王傲寒

## 自检
- [ ] 只修改本人负责文件，未引入 STL 或第三方数据结构库
- [ ] 核心 .c 文件已写归属注释，编译无警告
- [ ] 已处理 NULL、边界与内存释放
- [ ] 未提交构建产物与大体积数据
```

### 6.6 评审清单

1. PR 只解决一个问题，标题与提交规范一致；变更文件不越出 `03` 的文件边界，共享文件改动已提前通知。
2. 接口、错误码与 `02` 一致，有新增或回归用例并贴出运行结果，无构建产物与临时文件。
3. 主要检查项通过即可点合并，次要问题记录下来后续处理。

## 七、代码评审检查项

| 序号 | 检查项 | 通过标准 |
| --- | --- | --- |
| 1 | 是否只改本人负责文件 | 变更文件全部落在 `03` 的文件边界内 |
| 2 | 是否引入 STL 或第三方库 | 无容器类头文件与外部依赖 |
| 3 | 是否有归属注释 | 核心 `.c` 首行有「本人自研实现，禁止调包」与负责人 |
| 4 | 是否处理 NULL、边界与内存 | 入参校验、空结构、容量上限、创建与销毁成对 |
| 5 | 是否新增或更新测试 | 新功能有新用例，缺陷修复有回归用例 |
| 6 | 接口是否与 `02` 一致 | 函数名、参数、返回值、错误码逐字一致 |
| 7 | 是否有编译警告 | 约定编译选项下零警告 |
| 8 | 是否提交构建产物 | 无 `build/`、`*.exe`、`*.o`、`*.log`、大体积 CSV |

## 八、冲突预防

### 8.1 文件边界

| 成员 | 负责文件 |
| --- | --- |
| M1 | `include/common.h`、`include/song.h`、`include/app.h`、`include/avl.h`、`src/common.c`、`src/song.c`、`src/avl.c`、`src/app.c`、`src/main.c`、`tests/test_avl.c`、`CMakeLists.txt` |
| M2 | `include/hash_table.h`、`src/hash_table.c`、`tests/test_hash.c` |
| M3 | `include/trie.h`、`src/trie.c`、`tests/test_trie.c` |
| M4 | `include/heap.h`、`src/heap.c`、`tests/test_heap.c` |
| M5 | `include/playlist.h`、`src/playlist.c`、`tests/test_playlist.c` |
| M6 | `include/history.h`、`src/history.c`、`tests/test_history.c`、`tests/test_common.c`、`tests/test_integration.c`、`tools/gen_songs.c`、`tools/perf_bench.c` |

### 8.2 共享文件

共享文件为 `common.h`、`song.h`、`CMakeLists.txt`、`docs/*`，其中前三者由 M1 维护、`docs/*` 由各文档责任人维护。改动共享文件应先群内说明改动点与影响模块；涉及 `Song` 字段或错误码枚举时须取得受影响模块负责人确认，再提交 PR；新增源文件或测试目标前先说明。未作说明就改共享文件的改动，评审时退回补充说明。

### 8.3 接口基线与日常预防

1. 公共接口第 2 天确定基线，`common.h`、`song.h` 与六个模块头文件是全员共同准绳，签名改动需按下列流程同步。
2. 确需变更时先在 `02` 的接口变更记录表登记时间、内容、影响模块，通知全员，再改代码。
3. 变更方同步修改所有调用点，不得把编译失败留到集成阶段。

此外，建议每个工作日或隔日同步一次，分支尽量短、提交尽量小；单个 PR 建议控制在 400 行以内（建议值，不作为合并门槛）；避免两人长时间并行改同一文件，必要时按函数划清边界并当面说明。

## 九、冲突解决流程

### 9.1 步骤

1. 执行 `git fetch origin` 与 `git pull --rebase origin develop`，让冲突在本人分支暴露。
2. `git status` 列出冲突文件，逐个搜索 `<<<<<<<`、`=======`、`>>>>>>>`。
3. 逐文件分析双方逻辑，保留双方正确部分，手工合并成一个正确版本。
4. 严禁直接取 ours 或 theirs 了事，严禁删除对方逻辑快速通过冲突。
5. 解决后重新编译、跑相关模块测试、确认接口未被破坏。
6. `git add` 已解决文件，执行 `git rebase --continue` 继续变基。
7. 推送时使用 `--force-with-lease`（仅限本人分支），并通知对方复核。
8. 冲突涉及接口或共享类型时，必须同步更新 `02` 的接口变更记录并通知全员。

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

### 9.2 解决后复测

| 序号 | 复测项 | 通过标准 |
| --- | --- | --- |
| 1 | 全量编译 | 无错误；警告尽量清零，集成前处理完 |
| 2 | 本人模块测试 | 全部用例 PASS |
| 3 | 对方模块测试 | 至少编译通过并能跑通入口用例 |
| 4 | 接口一致性 | 与 `02` 一致，无重复定义 |
| 5 | 冲突标记 | 全仓库无残留 `<<<<<<<`、`>>>>>>>` |
| 6 | 复核确认 | 已在群内通知对方即可，不强制等待回复 |

## 十、禁止事项

| 序号 | 禁止行为 | 原因与正确做法 |
| --- | --- | --- |
| 1 | 对 `main` 直接 push，或对 `main`、`develop` 强推 | 覆盖他人提交、绕过发布控制；`main` 只经发布流程更新，`develop` 只推本人模块文件，强推仅限本人分支并用 `--force-with-lease` |
| 2 | 对共享分支 force push | 覆盖他人提交；只对本人分支用 `--force-with-lease` |
| 3 | 删除他人分支 | 丢失未合并工作；只删自己已合并的分支 |
| 4 | 提交密码、token、密钥 | 泄露凭据；用本地环境变量，不写入仓库 |
| 5 | 提交 `build/`、`*.exe`、`*.o`、大体积 CSV、`results/` | 仓库膨胀；由 `.gitignore` 排除，数据用工具生成 |
| 6 | 用 merge 把 `develop` 反向合进 `feature` | 交叉历史污染提交图；统一用 rebase |
| 7 | 一次提交混合格式化、重构与功能 | 无法评审与回滚；拆成独立提交 |
| 8 | 未说明就改共享头文件或构建脚本 | 引发全员编译失败；先通知再 PR |

## 十一、标签与版本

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

建议使用 annotated tag；轻量标签仅作临时标记，不作为发布基线。发布说明包含：本次实现的功能清单、已知问题与限制、测试规模（1 千 / 1 万 / 10 万）、主要负责人与评审人，写在 tag 信息或平台 release 页面，不另建文档。

## 十二、代码归属注释

```c
// 【本人自研实现，禁止调包】负责人：白意帆 学号：036254127
```

1. 位置固定在文件首行（`#include` 之前），不得写在函数内部或文件末尾；姓名与学号已确定，按分工表填写（以上示例为 M2 的 `hash_table.c`），其他未确定信息写「【待填写】」，禁止编造。
2. 单人负责文件由该模块负责人署名：`hash_table.c` 归 M2 白意帆、`trie.c` 归 M3 王傲寒、`heap.c` 归 M4 黎微微、`playlist.c` 归 M5 马铭彗、`history.c` 归 M6 黄红艳、`avl.c` 归 M1 利亿林；`tests/test_*.c` 由对应模块负责人标注。
3. 多人协作文件以核心结构负责人为准；集成与公共文件 `app.c`、`main.c`、`song.c`、`common.h` 由 M1 标注，`tools/` 下工具由 M6 标注。

## 十三、.gitignore 建议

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

说明：`data/sample_songs.csv` 是共用小样例，必须入库，其余 CSV 由 `tools/gen_songs.c` 生成；`results/` 只留本地，报告只提交汇总后的曲线图片与数据表；报告与 PPT 等二进制大文件通过群文件或共享目录分发，仓库只保留 Markdown 与源码；新增忽略规则走 PR，不允许各自维护不同规则。

## 十四、远程仓库初始化与权限

由 M1 在第 1 天完成，其他成员不重复建仓。

1. 创建私有仓库，仓库名建议 `music-playlist-ds`，默认分支 `main`。
2. 邀请 M2-M6 为 collaborator，可推送、可开 PR；分支保护设置为建议项，由 M1 视平台条件决定。
3. 建议保护 `main`：禁止直接推送、禁止强制推送、要求 PR、至少 1 个 approval；至少保证 `main` 不被误推。
4. `develop` 同样建议启用分支保护，但允许成员推送本人模块文件，共享文件改动走 PR。
5. 初始提交包含 `.gitignore`、`README.md`、`docs/` 骨架；推送后建立 `develop` 并打 `v0.1`。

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

## 十五、常见问题与处理

| 问题 | 处理步骤 |
| --- | --- |
| 忘记拉取就提交 | 先 `git stash`，再 `git pull --rebase origin develop`，然后 `git stash pop` 解决冲突后重新提交 |
| 推错分支 | 在正确分支 `cherry-pick` 该提交，错误分支 `git reset --hard HEAD~1` 撤回未推送提交；已推送时由 M1 确认后 revert |
| 提交了构建产物 | 执行 `git rm -r --cached build/`，确认 `.gitignore` 已覆盖，提交 `chore(build): 移除构建产物跟踪` |
| 误改他人文件 | 立即 `git restore <文件>` 还原；已提交则在 PR 中撤回并在群内说明 |
| rebase 冲突反复 | 缩小 PR 范围，先合并稳定部分，再重新切分支继续，不反复 abort 重试同一大改 |
| PR 太大 | 按「接口、实现、测试」或子功能拆成多个 PR 便于评审；400 行为建议值，不强制拆到该范围内 |
| 评审拖延 | 建议 24 小时内响应，作者可群内提醒；超过 2 天由 M1 协调或指定替补评审人 |

## 十六、每日协作节奏

| 时间 | 事项 | 负责人 | 产出 |
| --- | --- | --- | --- |
| 每日或隔日（不强制时间） | 简短同步 10 分钟以内：昨日完成、今日计划、当前阻塞；随后同步 `develop` 并 rebase 本人分支 | M1 组织，全员参与 | 任务确认、阻塞责任人、分支与基线对齐 |
| 当日或隔日（不强制时间点） | 至少一次提交推送 | 全员 | 可见的进度 |
| 合并窗口（时间自定） | 合入共享文件与接口相关 PR | M1 或授权成员 | `develop` 更新 |
| 当日结束 | 检查 `develop` 可编译、相关测试通过，并更新任务状态与次日计划 | M1 检查，全员更新 | 当日可集成基线与次日早会输入 |

## 十七、待确认项

| 序号 | 待确认项 | 说明 | 当前值 |
| --- | --- | --- | --- |
| 1 | 远程仓库平台 | GitHub、Gitee 或校内 GitLab，影响 PR 模板与保护分支配置入口 | 【待填写】 |
| 2 | 远程仓库地址 | HTTPS 或 SSH 地址，用于 `git remote add origin` | 【待填写】 |
| 3 | 成员账号 | 六名成员的平台用户名，用于邀请 collaborator 与指定评审人 | 【待填写】 |
| 4 | 是否启用分支保护 | `main`、`develop` 是否强制 PR 与 approval | 建议启用，至少保证 `main` 不被误推 |
| 5 | 评审人最终安排 | 是否按 M2 与 M3、M4 与 M5、M1 与 M6 固定交叉评审 | 建议按三对交叉，可按实际情况轮换 |
| 6 | 评审响应时限 | 建议 24 小时内响应，超过 2 天由 M1 协调或指定替补，可按作息调整 | 【待填写】 |
