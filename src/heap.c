// 实现 (4) 按发行时间或时长排序输出前 N 首（N 可为全部）
// 【本人自研实现，禁止调包】负责人：黎微微　学号：036254105

#include "heap.h"

#include <stddef.h>
#include <stdlib.h>



// ================= 黎微微负责的函数 ====================
Heap *heap_create(int capacity, SortKey key);
void heap_destroy(Heap *heap);
DsStatus heap_push(Heap *heap, Song *song);
Song *heap_pop(Heap *heap);
// ======================================================



struct Heap {
    Song **items;
    int size;
    int capacity;
    SortKey key;
};

// ===== 【黎微微负责的函数】 =====
Heap *heap_create(int capacity, SortKey key)
{
    Heap *heap;

    if (capacity <= 0) {
        return NULL;
    }
    if (key != SORT_KEY_RELEASE_DATE && key != SORT_KEY_DURATION) {
        return NULL;
    }

    heap = (Heap *)malloc(sizeof(Heap));
    if (heap == NULL) {
        return NULL;
    }

    heap->items = (Song **)malloc((size_t)capacity * sizeof(Song *));
    if (heap->items == NULL) {
        free(heap);
        return NULL;
    }

    heap->size = 0;
    heap->capacity = capacity;
    heap->key = key;
    return heap;
}

// ===== 【黎微微负责的函数】 =====
void heap_destroy(Heap *heap)
{
    if (heap == NULL) {
        return;
    }

    free(heap->items);
    heap->items = NULL;
    free(heap);
}

static int heap_song_value(const Song *song, SortKey key)
{
    if (key == SORT_KEY_DURATION) {
        return song->duration_sec;
    }
    return song->release_date;
}

static int heap_song_greater(const Song *a, const Song *b, SortKey key)
{
    int value_a = heap_song_value(a, key);
    int value_b = heap_song_value(b, key);

    if (value_a != value_b) {
        return value_a > value_b;
    }
    return a->id < b->id;
}

static void heap_swap(Song **items, int i, int j)
{
    Song *temp = items[i];

    items[i] = items[j];
    items[j] = temp;
}

// ===== 【黎微微负责的函数】 =====
DsStatus heap_push(Heap *heap, Song *song)
{
    int i;

    if (heap == NULL || song == NULL) {
        return DS_ERR_NULL;
    }
    if (heap->size >= heap->capacity) {
        return DS_ERR_FULL;
    }

    i = heap->size;
    heap->items[i] = song;
    heap->size++;

    while (i > 0) {
        int parent = (i - 1) / 2;

        if (!heap_song_greater(heap->items[i], heap->items[parent], heap->key)) {
            break;
        }
        heap_swap(heap->items, i, parent);
        i = parent;
    }

    return DS_OK;
}

// ===== 【黎微微负责的函数】 =====
Song *heap_pop(Heap *heap)
{
    Song *top;
    int i;

    if (heap == NULL || heap->size == 0) {
        return NULL;
    }

    top = heap->items[0];
    heap->items[0] = heap->items[heap->size - 1];
    heap->size--;

    i = 0;
    for (;;) {
        int left = 2 * i + 1;
        int right = 2 * i + 2;
        int bigger;

        if (left >= heap->size) {
            break;
        }

        bigger = left;
        if (right < heap->size
            && heap_song_greater(heap->items[right], heap->items[left], heap->key)) {
            bigger = right;
        }

        if (!heap_song_greater(heap->items[bigger], heap->items[i], heap->key)) {
            break;
        }

        heap_swap(heap->items, i, bigger);
        i = bigger;
    }

    return top;
}

static int min_heap_worse(const Song *a, const Song *b, SortKey key)
{
    int value_a = heap_song_value(a, key);
    int value_b = heap_song_value(b, key);

    if (value_a != value_b) {
        return value_a < value_b;
    }
    return a->id > b->id;
}

static void min_heap_sift_up(Heap *heap, int i)
{
    while (i > 0) {
        int parent = (i - 1) / 2;

        if (!min_heap_worse(heap->items[i], heap->items[parent], heap->key)) {
            break;
        }
        heap_swap(heap->items, i, parent);
        i = parent;
    }
}

static void min_heap_sift_down(Heap *heap, int i)
{
    for (;;) {
        int left = 2 * i + 1;
        int right = 2 * i + 2;
        int worse;

        if (left >= heap->size) {
            break;
        }

        worse = left;
        if (right < heap->size
            && min_heap_worse(heap->items[right], heap->items[left], heap->key)) {
            worse = right;
        }

        if (!min_heap_worse(heap->items[worse], heap->items[i], heap->key)) {
            break;
        }
        heap_swap(heap->items, i, worse);
        i = worse;
    }
}

static Song *min_heap_pop(Heap *heap)
{
    Song *worst = heap->items[0];

    heap->items[0] = heap->items[heap->size - 1];
    heap->size--;
    if (heap->size > 0) {
        min_heap_sift_down(heap, 0);
    }
    return worst;
}

DsStatus heap_top_n(Song **songs, int count, int n, SortKey key, SongList *out)
{
    Heap *heap;
    DsStatus status = DS_OK;
    int capacity;
    int start;
    int i;

    if (songs == NULL || out == NULL) {
        return DS_ERR_NULL;
    }
    if (n <= 0) {
        return DS_ERR_INVALID_ARG;
    }
    if (key != SORT_KEY_RELEASE_DATE && key != SORT_KEY_DURATION) {
        return DS_ERR_INVALID_ARG;
    }
    if (count <= 0) {
        return DS_OK;
    }

    capacity = (n < count) ? n : count;
    heap = heap_create(capacity, key);
    if (heap == NULL) {
        return DS_ERR_MEMORY;
    }

    for (i = 0; i < count; i++) {
        if (heap->size < heap->capacity) {

            heap->items[heap->size] = songs[i];
            heap->size++;
            min_heap_sift_up(heap, heap->size - 1);
        } else if (heap_song_greater(songs[i], heap->items[0], key)) {

            heap->items[0] = songs[i];
            min_heap_sift_down(heap, 0);
        }
    }

    start = out->count;
    while (heap->size > 0) {
        status = song_list_push(out, min_heap_pop(heap));
        if (status != DS_OK) {
            break;
        }
    }

    heap_destroy(heap);

    if (status != DS_OK) {
        return status;
    }

    for (i = 0; i < (out->count - start) / 2; i++) {
        Song *temp = out->items[start + i];

        out->items[start + i] = out->items[out->count - 1 - i];
        out->items[out->count - 1 - i] = temp;
    }

    return DS_OK;
}

static SortKey g_full_sort_key = SORT_KEY_DURATION;

static int full_sort_compare(const void *lhs, const void *rhs)
{
    const Song *a = *(const Song *const *)lhs;
    const Song *b = *(const Song *const *)rhs;
    int value_a;
    int value_b;

    if (g_full_sort_key == SORT_KEY_DURATION) {
        value_a = a->duration_sec;
        value_b = b->duration_sec;
    } else {
        value_a = a->release_date;
        value_b = b->release_date;
    }

    if (value_a != value_b) {

        return (value_a > value_b) ? -1 : 1;
    }
    if (a->id != b->id) {
        return (a->id < b->id) ? -1 : 1;
    }
    return 0;
}

DsStatus full_sort_top_n(Song **songs, int count, int n, SortKey key, SongList *out)
{
    Song **temp;
    DsStatus status = DS_OK;
    int take;
    int i;

    if (songs == NULL || out == NULL) {
        return DS_ERR_NULL;
    }
    if (n <= 0) {
        return DS_ERR_INVALID_ARG;
    }
    if (key != SORT_KEY_RELEASE_DATE && key != SORT_KEY_DURATION) {
        return DS_ERR_INVALID_ARG;
    }
    if (count <= 0) {
        return DS_OK;
    }

    temp = (Song **)malloc((size_t)count * sizeof(Song *));
    if (temp == NULL) {
        return DS_ERR_MEMORY;
    }
    for (i = 0; i < count; i++) {
        temp[i] = songs[i];
    }

    g_full_sort_key = key;
    qsort(temp, (size_t)count, sizeof(Song *), full_sort_compare);

    take = (n < count) ? n : count;
    for (i = 0; i < take; i++) {
        status = song_list_push(out, temp[i]);
        if (status != DS_OK) {
            break;
        }
    }

    free(temp);
    return status;
}
