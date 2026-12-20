// 实现 (2) 按歌名或歌手前缀检索
// 【本人自研实现，禁止调包】负责人：王傲寒　学号：036254101

#include "trie.h"

#include <stddef.h>
#include <stdlib.h>



// ================= 王傲寒负责的函数 ====================
Trie *trie_create(void);
void trie_destroy(Trie *trie);
DsStatus trie_insert(Trie *trie, const char *key, Song *song);
DsStatus trie_prefix_search(const Trie *trie, const char *prefix, SongList *out);
// ======================================================



typedef struct TrieNode {
    unsigned char ch;
    struct TrieNode *first_child;
    struct TrieNode *next_sibling;
    SongList songs;
} TrieNode;

struct Trie {
    TrieNode *root;
    int node_count;
};

static TrieNode *new_node(unsigned char ch)
{
    TrieNode *node = (TrieNode *)malloc(sizeof(TrieNode));

    if (node == NULL) {
        return NULL;
    }
    node->ch = ch;
    node->first_child = NULL;
    node->next_sibling = NULL;
    if (song_list_init(&node->songs) != DS_OK) {
        free(node);
        return NULL;
    }
    return node;
}

static void free_node(TrieNode *node)
{
    TrieNode *child;

    if (node == NULL) {
        return;
    }
    child = node->first_child;
    while (child != NULL) {
        TrieNode *next = child->next_sibling;
        free_node(child);
        child = next;
    }
    song_list_free(&node->songs);
    free(node);
}

// ===== 【王傲寒负责的函数】 =====
Trie *trie_create(void)
{
    Trie *trie = (Trie *)malloc(sizeof(Trie));

    if (trie == NULL) {
        return NULL;
    }
    trie->root = new_node('\0');
    if (trie->root == NULL) {
        free(trie);
        return NULL;
    }
    trie->node_count = 1;
    return trie;
}

// ===== 【王傲寒负责的函数】 =====
void trie_destroy(Trie *trie)
{
    if (trie == NULL) {
        return;
    }
    free_node(trie->root);
    free(trie);
}

static TrieNode *find_child(TrieNode *node, unsigned char ch)
{
    TrieNode *child = node->first_child;

    while (child != NULL) {
        if (child->ch == ch) {
            return child;
        }
        child = child->next_sibling;
    }
    return NULL;
}

// ===== 【王傲寒负责的函数】 =====
DsStatus trie_insert(Trie *trie, const char *key, Song *song)
{
    TrieNode *cur;
    int i;

    if (trie == NULL || key == NULL || song == NULL) {
        return DS_ERR_NULL;
    }
    if (key[0] == '\0') {
        return DS_ERR_INVALID_ARG;
    }

    cur = trie->root;
    for (i = 0; key[i] != '\0'; ++i) {
        unsigned char ch = (unsigned char)key[i];
        TrieNode *child = find_child(cur, ch);

        if (child == NULL) {

            child = new_node(ch);
            if (child == NULL) {
                return DS_ERR_MEMORY;
            }
            child->next_sibling = cur->first_child;
            cur->first_child = child;
            trie->node_count++;
        }
        cur = child;
    }

    for (i = 0; i < cur->songs.count; ++i) {
        if (cur->songs.items[i] == song) {
            return DS_OK;
        }
    }
    return song_list_push(&cur->songs, song);
}

static DsStatus collect_subtree(const TrieNode *node, SongList *out)
{
    int i;
    const TrieNode *child;
    DsStatus status;

    for (i = 0; i < node->songs.count; ++i) {
        status = song_list_push(out, node->songs.items[i]);
        if (status != DS_OK) {
            return status;
        }
    }
    for (child = node->first_child; child != NULL; child = child->next_sibling) {
        status = collect_subtree(child, out);
        if (status != DS_OK) {
            return status;
        }
    }
    return DS_OK;
}

// ===== 【王傲寒负责的函数】 =====
DsStatus trie_prefix_search(const Trie *trie, const char *prefix, SongList *out)
{
    TrieNode *cur;
    int i;

    if (trie == NULL || prefix == NULL || out == NULL) {
        return DS_ERR_NULL;
    }
    if (prefix[0] == '\0') {
        return DS_ERR_INVALID_ARG;
    }

    cur = trie->root;
    for (i = 0; prefix[i] != '\0'; ++i) {
        cur = find_child(cur, (unsigned char)prefix[i]);
        if (cur == NULL) {

            return DS_OK;
        }
    }

    return collect_subtree(cur, out);
}

int trie_node_count(const Trie *trie)
{
    if (trie == NULL) {
        return 0;
    }
    return trie->node_count;
}
