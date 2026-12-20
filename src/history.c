// 实现 (6) 播放历史入栈、回退上一首
// 【本人自研实现，禁止调包】负责人：黄红艳　学号：036254119

#include "history.h"

#include <stddef.h>
#include <stdlib.h>



// ================= 黄红艳负责的函数 ====================
History *history_create(void);
void history_destroy(History *history);
DsStatus history_pop(History *history, Song **out_song);
Song *history_peek(const History *history);
// ======================================================



#define HISTORY_INIT_CAPACITY 8

struct History {
    Song **items;
    int size;
    int capacity;
};

// ===== 【黄红艳负责的函数】 =====
History *history_create(void)
{
    History *history;

    history = (History *)malloc(sizeof(History));
    if (history == NULL) {
        return NULL;
    }

    history->items = (Song **)malloc(HISTORY_INIT_CAPACITY * sizeof(Song *));
    if (history->items == NULL) {
        free(history);
        return NULL;
    }

    history->size = 0;
    history->capacity = HISTORY_INIT_CAPACITY;
    return history;
}

// ===== 【黄红艳负责的函数】 =====
void history_destroy(History *history)
{
    if (history == NULL) {
        return;
    }

    free(history->items);
    history->items = NULL;
    history->size = 0;
    history->capacity = 0;
    free(history);
}

DsStatus history_push(History *history, Song *song)
{
    if (history == NULL || song == NULL) {
        return DS_ERR_NULL;
    }

    if (history->size >= history->capacity) {
        int new_capacity = history->capacity * 2;
        Song **new_items = (Song **)realloc(history->items,
                                            (size_t)new_capacity * sizeof(Song *));

        if (new_items == NULL) {
            return DS_ERR_MEMORY;
        }
        history->items = new_items;
        history->capacity = new_capacity;
    }

    history->items[history->size] = song;
    history->size++;
    return DS_OK;
}

// ===== 【黄红艳负责的函数】 =====
DsStatus history_pop(History *history, Song **out_song)
{
    if (history == NULL || out_song == NULL) {
        return DS_ERR_NULL;
    }
    if (history->size == 0) {
        return DS_ERR_EMPTY;
    }

    history->size--;
    *out_song = history->items[history->size];
    return DS_OK;
}

// ===== 【黄红艳负责的函数】 =====
Song *history_peek(const History *history)
{
    if (history == NULL || history->size == 0) {
        return NULL;
    }

    return history->items[history->size - 1];
}

bool history_is_empty(const History *history)
{
    if (history == NULL) {
        return true;
    }
    return history->size == 0;
}

int history_size(const History *history)
{
    if (history == NULL) {
        return 0;
    }
    return history->size;
}
