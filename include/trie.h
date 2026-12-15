/*
 * 文件：trie.h
 * 模块：Trie 前缀检索（M3）
 * 标注：【AI 可辅助】Day 1 接口草案，本人复核后作为第 2 天接口基线
 * 说明：歌名与歌手各建一棵 Trie；节点采用 first-child/next-sibling。
 */
#ifndef DS_TRIE_H
#define DS_TRIE_H

#include "common.h"

typedef struct Trie Trie;

Trie *trie_create(void);
void trie_destroy(Trie *trie);
DsStatus trie_insert(Trie *trie, const char *key, Song *song);
DsStatus trie_prefix_search(const Trie *trie, const char *prefix, SongList *out);
int trie_node_count(const Trie *trie);

/*
 * 约定：
 * - key 或 prefix 为空串返回 DS_ERR_INVALID_ARG。
 * - 无匹配返回 DS_OK，out 保持为空或原有内容。
 * - 结果写入调用方已初始化的 out，元素为借用 Song *。
 * - 去重由集成层用 visited 标记完成，Trie 不依赖哈希表。
 * - trie_destroy 递归释放节点与终止节点上的匹配链表。
 */

#endif /* DS_TRIE_H */
