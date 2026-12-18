/*
 * 文件：http_server.c
 * 模块：第 2 期 Web 服务层——C11 HTTP 服务与 REST 路由
 * 说明：不引入第三方库，用 Winsock / POSIX Socket 抽象实现最小 HTTP/1.1 服务，
 *       把六个数据结构模块的公开接口完整包装为 REST，并托管前端构建产物。
 */

#include "server.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
#include <winsock2.h>
#include <windows.h>
#include <ws2tcpip.h>
typedef SOCKET socket_handle;
#define INVALID_SOCKET_HANDLE INVALID_SOCKET
#else
#include <arpa/inet.h>
#include <dirent.h>
#include <netdb.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
typedef int socket_handle;
#define INVALID_SOCKET_HANDLE (-1)
#define closesocket close
#endif

#include "avl.h"
#include "common.h"
#include "hash_table.h"
#include "heap.h"
#include "history.h"
#include "json.h"
#include "playlist.h"
#include "song.h"
#include "trie.h"

#define HEADER_MAX 32768
#define BODY_MAX 65536
#define PATH_MAX_LEN 2048
#define TEXT_MAX 256
#define DEFAULT_LIMIT 60
#define MAX_LIMIT 500
#define REMOTE_HOST_MAX 128
#define REMOTE_PATH_MAX 2048
#define REMOTE_BODY_MAX (256 * 1024)
#define REMOTE_TIMEOUT_MS 4000

typedef struct {
    char data_dir[512];
    char dist_dir[512];
    char results_dir[512];
    char dataset[256];
    Song *songs;
    int count;
    Song **refs;
    unsigned char *visited;
    AvlTree *date_tree;
    AvlTree *dur_tree;
    HashTable *hash;
    Trie *title_trie;
    Trie *artist_trie;
    Playlist *playlist;
    History *history;
    double load_ms;
    double started_ms;
} Server;

typedef struct {
    char method[8];
    char path[PATH_MAX_LEN];
    char query[PATH_MAX_LEN];
    char *body;
    size_t body_len;
} Request;

/* ---------- 时间与基础工具 ---------- */

static double now_ms(void)
{
#ifdef _WIN32
    static LARGE_INTEGER freq;
    static int ready = 0;
    LARGE_INTEGER counter;

    if (!ready) {
        QueryPerformanceFrequency(&freq);
        ready = 1;
    }
    QueryPerformanceCounter(&counter);
    return (double)counter.QuadPart * 1000.0 / (double)freq.QuadPart;
#else
    struct timespec ts;

    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1000000.0;
#endif
}

static void copy_text(char *dst, size_t size, const char *src)
{
    size_t len;

    if (dst == NULL || size == 0) {
        return;
    }
    if (src == NULL) {
        dst[0] = '\0';
        return;
    }

    len = strlen(src);
    if (len >= size) {
        len = size - 1;
    }
    memcpy(dst, src, len);
    dst[len] = '\0';
}

static int ends_with_csv(const char *name)
{
    size_t len = strlen(name);

    return len > 4 && strcmp(name + len - 4, ".csv") == 0;
}

static int file_exists(const char *path)
{
    FILE *file;

    if (path == NULL) {
        return 0;
    }
    file = fopen(path, "rb");
    if (file == NULL) {
        return 0;
    }
    fclose(file);
    return 1;
}

static const char *const csv_field_name[2] = {"release_date", "duration_sec"};

static int parse_sort_key(const char *text, SortKey *out_key)
{
    if (text == NULL || out_key == NULL) {
        return 0;
    }
    if (strcmp(text, "duration") == 0 || strcmp(text, "duration_sec") == 0) {
        *out_key = SORT_KEY_DURATION;
        return 1;
    }
    if (strcmp(text, "release_date") == 0 || strcmp(text, "date") == 0) {
        *out_key = SORT_KEY_RELEASE_DATE;
        return 1;
    }
    return 0;
}

/* ---------- 数据加载与索引重建 ---------- */

static void server_free_indexes(Server *sv)
{
    if (sv == NULL) {
        return;
    }
    playlist_destroy(sv->playlist);
    history_destroy(sv->history);
    trie_destroy(sv->title_trie);
    trie_destroy(sv->artist_trie);
    hash_destroy(sv->hash);
    avl_destroy(sv->date_tree);
    avl_destroy(sv->dur_tree);
    sv->playlist = NULL;
    sv->history = NULL;
    sv->title_trie = NULL;
    sv->artist_trie = NULL;
    sv->hash = NULL;
    sv->date_tree = NULL;
    sv->dur_tree = NULL;
}

static void server_free_data(Server *sv)
{
    if (sv == NULL) {
        return;
    }
    free(sv->visited);
    sv->visited = NULL;
    free(sv->refs);
    sv->refs = NULL;
    song_store_free(sv->songs);
    sv->songs = NULL;
    sv->count = 0;
}

static int server_build_indexes(Server *sv)
{
    int i;

    sv->date_tree = avl_create(SORT_KEY_RELEASE_DATE);
    sv->dur_tree = avl_create(SORT_KEY_DURATION);
    sv->hash = hash_create(sv->count * 2);
    sv->title_trie = trie_create();
    sv->artist_trie = trie_create();
    sv->playlist = playlist_create();
    sv->history = history_create();

    if (sv->date_tree == NULL || sv->dur_tree == NULL || sv->hash == NULL
        || sv->title_trie == NULL || sv->artist_trie == NULL || sv->playlist == NULL
        || sv->history == NULL) {
        return 0;
    }

    for (i = 0; i < sv->count; i++) {
        Song *song = &sv->songs[i];

        if (avl_insert(sv->date_tree, song) != DS_OK
            || avl_insert(sv->dur_tree, song) != DS_OK
            || hash_insert(sv->hash, song) != DS_OK
            || trie_insert(sv->title_trie, song->title, song) != DS_OK
            || trie_insert(sv->artist_trie, song->artist, song) != DS_OK) {
            return 0;
        }
        sv->refs[i] = song;
    }
    return 1;
}

static int server_load_dataset(Server *sv, const char *name)
{
    char path[768];
    Song *songs = NULL;
    int count = 0;
    double started;
    DsStatus status;

    if (sv == NULL || name == NULL || name[0] == '\0') {
        return 0;
    }

    snprintf(path, sizeof(path), "%s/%s", sv->data_dir, name);
    started = now_ms();
    status = song_store_load_csv(path, &songs, &count);
    if (status != DS_OK || count <= 0) {
        song_store_free(songs);
        return 0;
    }

    server_free_indexes(sv);
    server_free_data(sv);

    sv->songs = songs;
    sv->count = count;
    sv->refs = (Song **)malloc((size_t)count * sizeof(Song *));
    sv->visited = (unsigned char *)malloc((size_t)count);
    if (sv->refs == NULL || sv->visited == NULL) {
        server_free_data(sv);
        return 0;
    }
    memset(sv->visited, 0, (size_t)count);

    if (!server_build_indexes(sv)) {
        server_free_indexes(sv);
        server_free_data(sv);
        return 0;
    }

    sv->load_ms = now_ms() - started;
    copy_text(sv->dataset, sizeof(sv->dataset), name);
    return 1;
}

/* ---------- 查询串与 JSON 输出 ---------- */

static void url_decode(const char *src, char *dst, size_t size)
{
    size_t used = 0;

    while (*src != '\0' && used + 1 < size) {
        if (*src == '%' && isxdigit((unsigned char)src[1]) && isxdigit((unsigned char)src[2])) {
            char hex[3];

            hex[0] = src[1];
            hex[1] = src[2];
            hex[2] = '\0';
            dst[used++] = (char)strtol(hex, NULL, 16);
            src += 3;
        } else if (*src == '+') {
            dst[used++] = ' ';
            src++;
        } else {
            dst[used++] = *src++;
        }
    }
    dst[used] = '\0';
}

static const char *query_value(const char *query, const char *key)
{
    size_t key_len;
    const char *p;

    if (query == NULL || key == NULL || key[0] == '\0') {
        return NULL;
    }

    key_len = strlen(key);
    p = query;
    while (*p != '\0') {
        if (strncmp(p, key, key_len) == 0 && p[key_len] == '=') {
            return p + key_len + 1;
        }
        p = strchr(p, '&');
        if (p == NULL) {
            return NULL;
        }
        p++;
    }
    return NULL;
}

static int query_string(const char *query, const char *key, char *out, size_t size)
{
    const char *value = query_value(query, key);
    const char *end;
    size_t len;

    if (value == NULL) {
        return 0;
    }

    end = strchr(value, '&');
    len = (end != NULL) ? (size_t)(end - value) : strlen(value);
    if (len + 1 > size) {
        len = size - 1;
    }
    {
        char raw[PATH_MAX_LEN];

        if (len >= sizeof(raw)) {
            len = sizeof(raw) - 1;
        }
        memcpy(raw, value, len);
        raw[len] = '\0';
        url_decode(raw, out, size);
    }
    return 1;
}

static long query_int(const char *query, const char *key, long fallback)
{
    char text[64];
    char *end = NULL;
    long value;

    if (!query_string(query, key, text, sizeof(text)) || text[0] == '\0') {
        return fallback;
    }
    value = strtol(text, &end, 10);
    if (end == text) {
        return fallback;
    }
    return value;
}

static int query_has(const char *query, const char *key)
{
    return query_value(query, key) != NULL;
}

static void json_song(JsonBuf *buf, const Song *song)
{
    if (song == NULL) {
        json_raw(buf, "null");
        return;
    }

    json_raw(buf, "{\"id\":");
    json_int(buf, song->id);
    json_raw(buf, ",\"title\":");
    json_string(buf, song->title);
    json_raw(buf, ",\"artist\":");
    json_string(buf, song->artist);
    json_raw(buf, ",\"releaseDate\":");
    json_int(buf, song->release_date);
    json_raw(buf, ",\"durationSec\":");
    json_int(buf, song->duration_sec);
    json_raw(buf, "}");
}

static void json_song_list(JsonBuf *buf, const SongList *list, int limit)
{
    int i;
    int total = list->count;

    json_raw(buf, "[");
    if (limit > total) {
        limit = total;
    }
    for (i = 0; i < limit; i++) {
        if (i > 0) {
            json_raw(buf, ",");
        }
        json_song(buf, list->items[i]);
    }
    json_raw(buf, "]");
}

static void json_error(JsonBuf *buf, int code, const char *message)
{
    json_reset(buf);
    json_raw(buf, "{\"error\":{\"code\":");
    json_int(buf, code);
    json_raw(buf, ",\"message\":");
    json_string(buf, message);
    json_raw(buf, "}}");
}

/* ---------- 线性基线（用于与索引结构做同条件对比） ---------- */

static Song *linear_find_id(Server *sv, int id)
{
    int i;

    for (i = 0; i < sv->count; i++) {
        if (sv->refs[i]->id == id) {
            return sv->refs[i];
        }
    }
    return NULL;
}

static DsStatus linear_filter(Server *sv, SortKey key, int low, int high, SongList *out)
{
    int i;

    for (i = 0; i < sv->count; i++) {
        int value = (key == SORT_KEY_DURATION) ? sv->refs[i]->duration_sec
                                              : sv->refs[i]->release_date;

        if (value >= low && value <= high) {
            DsStatus status = song_list_push(out, sv->refs[i]);

            if (status != DS_OK) {
                return status;
            }
        }
    }
    return DS_OK;
}

static DsStatus linear_prefix(Server *sv, const char *prefix, SongList *out)
{
    size_t len = strlen(prefix);
    int i;

    for (i = 0; i < sv->count; i++) {
        Song *song = sv->refs[i];

        if (strncmp(song->title, prefix, len) == 0
            || strncmp(song->artist, prefix, len) == 0) {
            DsStatus status = song_list_push(out, song);

            if (status != DS_OK) {
                return status;
            }
        }
    }
    return DS_OK;
}

/* ---------- 排序 ---------- */

static SortKey g_sort_key = SORT_KEY_RELEASE_DATE;
static int g_sort_desc = 0;

static int cmp_by_id_asc(const void *left, const void *right)
{
    const Song *a = *(Song *const *)left;
    const Song *b = *(Song *const *)right;

    return (a->id > b->id) - (a->id < b->id);
}

static int song_field(const Song *song, SortKey key)
{
    return (key == SORT_KEY_DURATION) ? song->duration_sec : song->release_date;
}

static int cmp_refs(const void *left, const void *right)
{
    const Song *a = *(Song *const *)left;
    const Song *b = *(Song *const *)right;
    int va = song_field(a, g_sort_key);
    int vb = song_field(b, g_sort_key);

    if (va != vb) {
        return g_sort_desc ? (vb > va) - (vb < va) : (va > vb) - (va < vb);
    }
    return (a->id > b->id) - (a->id < b->id);
}

/* ---------- 业务处理：元信息与数据源 ---------- */

static int count_csv_rows(const char *path, long *rows, long *bytes)
{
    FILE *file;
    char line[2048];
    long lines = 0;
    long total = 0;

    file = fopen(path, "rb");
    if (file == NULL) {
        return 0;
    }

    while (fgets(line, (int)sizeof(line), file) != NULL) {
        size_t len = strlen(line);

        total += (long)len;
        if (len > 0 && line[len - 1] == '\n') {
            lines++;
        }
    }
    fclose(file);

    *rows = (lines > 0) ? lines - 1 : 0;
    *bytes = total;
    return 1;
}

static void handle_datasets(Server *sv, JsonBuf *buf)
{
    char pattern_dir[1024];
    int first = 1;

    json_raw(buf, "{\"dataDir\":");
    json_string(buf, sv->data_dir);
    json_raw(buf, ",\"items\":[");

#ifdef _WIN32

    {
        WIN32_FIND_DATAA found;
        HANDLE handle;
        char pattern[768];

        snprintf(pattern, sizeof(pattern), "%s/*.csv", sv->data_dir);
        handle = FindFirstFileA(pattern, &found);
        if (handle != INVALID_HANDLE_VALUE) {
            do {
                long rows = 0;
                long bytes = 0;

                if (found.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
                    continue;
                }
                if (!ends_with_csv(found.cFileName)) {
                    continue;
                }
                snprintf(pattern_dir, sizeof(pattern_dir), "%s/%s", sv->data_dir,
                         found.cFileName);
                count_csv_rows(pattern_dir, &rows, &bytes);
                if (!first) {
                    json_raw(buf, ",");
                }
                first = 0;
                json_raw(buf, "{\"name\":");
                json_string(buf, found.cFileName);
                json_raw(buf, ",\"rows\":");
                json_int(buf, rows);
                json_raw(buf, ",\"bytes\":");
                json_int(buf, bytes);
                json_raw(buf, ",\"active\":");
                json_bool(buf, strcmp(found.cFileName, sv->dataset) == 0);
                json_raw(buf, "}");
            } while (FindNextFileA(handle, &found));
            FindClose(handle);
        }
    }

#else

    {
        DIR *dir = opendir(sv->data_dir);
        struct dirent *entry;

        if (dir != NULL) {
            while ((entry = readdir(dir)) != NULL) {
                long rows = 0;
                long bytes = 0;

                if (!ends_with_csv(entry->d_name)) {
                    continue;
                }
                snprintf(pattern_dir, sizeof(pattern_dir), "%s/%s", sv->data_dir,
                         entry->d_name);
                if (!count_csv_rows(pattern_dir, &rows, &bytes)) {
                    continue;
                }
                if (!first) {
                    json_raw(buf, ",");
                }
                first = 0;
                json_raw(buf, "{\"name\":");
                json_string(buf, entry->d_name);
                json_raw(buf, ",\"rows\":");
                json_int(buf, rows);
                json_raw(buf, ",\"bytes\":");
                json_int(buf, bytes);
                json_raw(buf, ",\"active\":");
                json_bool(buf, strcmp(entry->d_name, sv->dataset) == 0);
                json_raw(buf, "}");
            }
            closedir(dir);
        }
    }

#endif

    json_raw(buf, "]}");
}

static void handle_meta(Server *sv, JsonBuf *buf)
{
    time_t stamp = time(NULL);
    struct tm local;
    char clock_text[32];
    double memory_mb;

    memory_mb = (double)((size_t)sv->count * (sizeof(Song) + sizeof(Song *))) / (1024.0 * 1024.0);

#ifdef _WIN32
    localtime_s(&local, &stamp);
#else
    local = *localtime(&stamp);
#endif
    strftime(clock_text, sizeof(clock_text), "%Y-%m-%d %H:%M:%S", &local);

    json_raw(buf, "{\"dataset\":");
    json_string(buf, sv->dataset);
    json_raw(buf, ",\"count\":");
    json_int(buf, sv->count);
    json_raw(buf, ",\"loadMs\":");
    json_double(buf, sv->load_ms, 3);
    json_raw(buf, ",\"memoryMb\":");
    json_double(buf, memory_mb, 2);
    json_raw(buf, ",\"uptimeSec\":");
    json_double(buf, (now_ms() - sv->started_ms) / 1000.0, 0);
    json_raw(buf, ",\"serverTime\":");
    json_string(buf, clock_text);
    json_raw(buf, ",\"indexes\":{\"hash\":");
    json_int(buf, hash_size(sv->hash));
    json_raw(buf, ",\"avlDate\":");
    json_int(buf, avl_size(sv->date_tree));
    json_raw(buf, ",\"avlDuration\":");
    json_int(buf, avl_size(sv->dur_tree));
    json_raw(buf, ",\"trieTitleNodes\":");
    json_int(buf, trie_node_count(sv->title_trie));
    json_raw(buf, ",\"trieArtistNodes\":");
    json_int(buf, trie_node_count(sv->artist_trie));
    json_raw(buf, ",\"playlist\":");
    json_int(buf, playlist_size(sv->playlist));
    json_raw(buf, ",\"history\":");
    json_int(buf, history_size(sv->history));
    json_raw(buf, "}}");
}

static void handle_datasets_activate(Server *sv, const Request *req, JsonBuf *buf)
{
    char name[TEXT_MAX];
    long id_value = 0;

    if (!json_body_string(req->body, "name", name, sizeof(name))
        && !query_string(req->query, "name", name, sizeof(name))) {
        json_error(buf, (int)DS_ERR_INVALID_ARG, "缺少 name 参数");
        return;
    }
    if (strstr(name, "..") != NULL || strchr(name, '/') != NULL || strchr(name, '\\') != NULL) {
        json_error(buf, (int)DS_ERR_INVALID_ARG, "文件名非法");
        return;
    }
    (void)id_value;

    if (!server_load_dataset(sv, name)) {
        json_error(buf, (int)DS_ERR_IO, "加载数据集失败");
        return;
    }

    handle_meta(sv, buf);
}

/* ---------- 业务处理：歌曲库 ---------- */

static void handle_songs(Server *sv, const Request *req, JsonBuf *buf)
{
    char keyword[TEXT_MAX];
    char artist[TEXT_MAX];
    char sort_text[32];
    long offset = query_int(req->query, "offset", 0);
    long limit = query_int(req->query, "limit", DEFAULT_LIMIT);
    Song **pool;
    int total;
    int i;
    int written = 0;
    double started;
    int has_keyword;
    int has_artist;
    int desc = 0;

    if (limit <= 0) {
        limit = DEFAULT_LIMIT;
    }
    if (limit > MAX_LIMIT) {
        limit = MAX_LIMIT;
    }
    if (offset < 0) {
        offset = 0;
    }

    has_keyword = query_string(req->query, "keyword", keyword, sizeof(keyword));
    has_artist = query_string(req->query, "artist", artist, sizeof(artist));
    if (!query_string(req->query, "sort", sort_text, sizeof(sort_text))) {
        copy_text(sort_text, sizeof(sort_text), "id");
    }
    if (strcmp(sort_text, "release_date") == 0 || strcmp(sort_text, "duration") == 0) {
        parse_sort_key(sort_text, &g_sort_key);
    } else {
        copy_text(sort_text, sizeof(sort_text), "id");
        g_sort_key = SORT_KEY_RELEASE_DATE;
    }
    if (query_has(req->query, "order")) {
        char order[16];

        query_string(req->query, "order", order, sizeof(order));
        desc = (strcmp(order, "desc") == 0);
    }
    g_sort_desc = desc;

    started = now_ms();
    pool = (Song **)malloc((size_t)sv->count * sizeof(Song *));
    if (pool == NULL) {
        json_error(buf, (int)DS_ERR_MEMORY, "内存不足");
        return;
    }

    total = 0;
    for (i = 0; i < sv->count; i++) {
        Song *song = sv->refs[i];

        if (has_keyword && keyword[0] != '\0' && strstr(song->title, keyword) == NULL
            && strstr(song->artist, keyword) == NULL) {
            continue;
        }
        if (has_artist && artist[0] != '\0' && strstr(song->artist, artist) == NULL) {
            continue;
        }
        pool[total++] = song;
    }

    if (strcmp(sort_text, "id") != 0) {
        qsort(pool, (size_t)total, sizeof(Song *), cmp_refs);
    } else if (desc) {
        qsort(pool, (size_t)total, sizeof(Song *), cmp_by_id_asc);
        for (i = 0; i < total / 2; i++) {
            Song *tmp = pool[i];

            pool[i] = pool[total - 1 - i];
            pool[total - 1 - i] = tmp;
        }
    } else {
        qsort(pool, (size_t)total, sizeof(Song *), cmp_by_id_asc);
    }

    json_raw(buf, "{\"total\":");
    json_int(buf, total);
    json_raw(buf, ",\"offset\":");
    json_int(buf, offset);
    json_raw(buf, ",\"limit\":");
    json_int(buf, limit);
    json_raw(buf, ",\"sort\":");
    json_string(buf, sort_text);
    json_raw(buf, ",\"items\":[");
    for (i = (int)offset; i < total && written < (int)limit; i++) {
        if (written > 0) {
            json_raw(buf, ",");
        }
        json_song(buf, pool[i]);
        written++;
    }
    json_raw(buf, "],\"tookMs\":");
    json_double(buf, now_ms() - started, 3);
    json_raw(buf, "}");

    free(pool);
}

static void handle_song_by_id(Server *sv, const char *id_text, JsonBuf *buf)
{
    long id;
    char *end = NULL;
    Song *song;
    double started;

    if (id_text == NULL || id_text[0] == '\0') {
        json_error(buf, (int)DS_ERR_INVALID_ARG, "编号不能为空");
        return;
    }
    id = strtol(id_text, &end, 10);
    if (end == id_text || id <= 0 || id > 2147483647L) {
        json_error(buf, (int)DS_ERR_INVALID_ARG, "编号必须是正整数");
        return;
    }

    started = now_ms();
    song = hash_find(sv->hash, (int)id);
    if (song == NULL) {
        json_error(buf, (int)DS_ERR_NOT_FOUND, "未找到该编号的歌曲");
        return;
    }

    json_raw(buf, "{\"source\":\"hash\",\"tookMs\":");
    json_double(buf, now_ms() - started, 4);
    json_raw(buf, ",\"song\":");
    json_song(buf, song);
    json_raw(buf, "}");
}

/* ---------- 业务处理：索引查询 ---------- */

static void handle_hash_probe(Server *sv, const char *id_text, JsonBuf *buf)
{
    long id;
    char *end = NULL;
    Song *song;
    int before;
    int after;
    double remove_start;
    double remove_ms;
    double insert_start;
    double insert_ms;
    DsStatus status;

    if (id_text == NULL || id_text[0] == '\0') {
        json_error(buf, (int)DS_ERR_INVALID_ARG, "编号不能为空");
        return;
    }
    id = strtol(id_text, &end, 10);
    if (end == id_text || id <= 0) {
        json_error(buf, (int)DS_ERR_INVALID_ARG, "编号必须是正整数");
        return;
    }

    song = hash_find(sv->hash, (int)id);
    if (song == NULL) {
        json_error(buf, (int)DS_ERR_NOT_FOUND, "编号不存在");
        return;
    }
    before = hash_size(sv->hash);

    /* 探针：先摘链再原位插回，既真实调用 hash_remove，又不破坏索引一致性。 */
    remove_start = now_ms();
    status = hash_remove(sv->hash, (int)id);
    remove_ms = now_ms() - remove_start;
    if (status != DS_OK) {
        json_error(buf, (int)status, ds_status_message(status));
        return;
    }

    insert_start = now_ms();
    status = hash_insert(sv->hash, song);
    insert_ms = now_ms() - insert_start;
    if (status != DS_OK) {
        json_error(buf, (int)status, "回插失败，哈希索引已不一致，请重建数据集");
        return;
    }
    after = hash_size(sv->hash);

    json_raw(buf, "{\"ok\":");
    json_bool(buf, before == after);
    json_raw(buf, ",\"id\":");
    json_int(buf, id);
    json_raw(buf, ",\"title\":");
    json_string(buf, song->title);
    json_raw(buf, ",\"removeMs\":");
    json_double(buf, remove_ms, 4);
    json_raw(buf, ",\"insertMs\":");
    json_double(buf, insert_ms, 4);
    json_raw(buf, ",\"sizeBefore\":");
    json_int(buf, before);
    json_raw(buf, ",\"sizeAfter\":");
    json_int(buf, after);
    json_raw(buf, "}");
}

static void handle_avl_find(Server *sv, const Request *req, JsonBuf *buf)
{
    char key_text[32];
    SortKey key;
    long value;
    long id;
    Song *song;
    double started;

    if (!query_string(req->query, "key", key_text, sizeof(key_text))) {
        copy_text(key_text, sizeof(key_text), "release_date");
    }
    if (!parse_sort_key(key_text, &key)) {
        json_error(buf, (int)DS_ERR_INVALID_ARG, "key 只支持 release_date 或 duration");
        return;
    }
    value = query_int(req->query, "value", 0);
    id = query_int(req->query, "id", 0);
    if (value <= 0 || id <= 0) {
        json_error(buf, (int)DS_ERR_INVALID_ARG, "value 与 id 必须为正整数");
        return;
    }

    started = now_ms();
    song = avl_find(key == SORT_KEY_DURATION ? sv->dur_tree : sv->date_tree, (int)value,
                    (int)id);
    if (song == NULL) {
        json_error(buf, (int)DS_ERR_NOT_FOUND, "AVL 中未找到该复合键");
        return;
    }

    json_raw(buf, "{\"source\":\"avl\",\"tookMs\":");
    json_double(buf, now_ms() - started, 4);
    json_raw(buf, ",\"song\":");
    json_song(buf, song);
    json_raw(buf, "}");
}

static void handle_range(Server *sv, const Request *req, JsonBuf *buf)
{
    char key_text[32];
    char algo[TEXT_MAX];
    SortKey key;
    long low;
    long high;
    long limit = query_int(req->query, "limit", 100);
    SongList out;
    DsStatus status;
    double started;
    double took;
    double baseline = -1;
    int compare = query_has(req->query, "compare");
    int i;

    if (!query_string(req->query, "key", key_text, sizeof(key_text))) {
        copy_text(key_text, sizeof(key_text), "release_date");
    }
    if (!parse_sort_key(key_text, &key)) {
        json_error(buf, (int)DS_ERR_INVALID_ARG, "key 只支持 release_date 或 duration");
        return;
    }
    low = query_int(req->query, "low", 0);
    high = query_int(req->query, "high", 0);
    if (low <= 0 || high <= 0) {
        json_error(buf, (int)DS_ERR_INVALID_ARG, "low 与 high 必须为正整数");
        return;
    }
    if (!query_string(req->query, "algo", algo, sizeof(algo))) {
        copy_text(algo, sizeof(algo), "avl");
    }
    if (limit <= 0) {
        limit = 100;
    }
    if (limit > MAX_LIMIT) {
        limit = MAX_LIMIT;
    }

    status = song_list_init(&out);
    if (status != DS_OK) {
        json_error(buf, (int)status, ds_status_message(status));
        return;
    }

    started = now_ms();
    if (strcmp(algo, "linear") == 0) {
        status = linear_filter(sv, key, (int)low, (int)high, &out);
    } else {
        status = avl_range_query(key == SORT_KEY_DURATION ? sv->dur_tree : sv->date_tree,
                                 (int)low, (int)high, &out);
    }
    took = now_ms() - started;

    if (status != DS_OK) {
        json_error(buf, (int)status, ds_status_message(status));
        song_list_free(&out);
        return;
    }

    if (compare) {
        SongList base;

        if (song_list_init(&base) == DS_OK) {
            double base_start = now_ms();

            if (strcmp(algo, "linear") == 0) {
                (void)avl_range_query(key == SORT_KEY_DURATION ? sv->dur_tree : sv->date_tree,
                                     (int)low, (int)high, &base);
            } else {
                (void)linear_filter(sv, key, (int)low, (int)high, &base);
            }
            baseline = now_ms() - base_start;
            song_list_free(&base);
        }
    }

    json_raw(buf, "{\"key\":");
    json_string(buf, csv_field_name[key == SORT_KEY_DURATION ? 1 : 0]);
    json_raw(buf, ",\"algo\":");
    json_string(buf, algo);
    json_raw(buf, ",\"low\":");
    json_int(buf, low);
    json_raw(buf, ",\"high\":");
    json_int(buf, high);
    json_raw(buf, ",\"total\":");
    json_int(buf, out.count);
    json_raw(buf, ",\"items\":");
    json_song_list(buf, &out, (int)limit);
    json_raw(buf, ",\"truncated\":");
    json_bool(buf, out.count > (int)limit);
    json_raw(buf, ",\"tookMs\":");
    json_double(buf, took, 4);
    if (compare) {
        json_raw(buf, ",\"baselineMs\":");
        json_double(buf, baseline, 4);
    }
    json_raw(buf, "}");
    song_list_free(&out);
    (void)i;
}

static void handle_prefix(Server *sv, const Request *req, JsonBuf *buf)
{
    char query[TEXT_MAX];
    char algo[TEXT_MAX];
    long limit = query_int(req->query, "limit", 100);
    SongList out;
    SongList artist_hits;
    DsStatus status;
    double started;
    double took;
    double baseline = -1;
    int compare = query_has(req->query, "compare");
    int i;

    if (!query_string(req->query, "q", query, sizeof(query)) || query[0] == '\0') {
        json_error(buf, (int)DS_ERR_INVALID_ARG, "q 不能为空");
        return;
    }
    if (!query_string(req->query, "algo", algo, sizeof(algo))) {
        copy_text(algo, sizeof(algo), "trie");
    }
    if (limit <= 0) {
        limit = 100;
    }
    if (limit > MAX_LIMIT) {
        limit = MAX_LIMIT;
    }

    if (song_list_init(&out) != DS_OK) {
        json_error(buf, (int)DS_ERR_MEMORY, "内存不足");
        return;
    }
    if (song_list_init(&artist_hits) != DS_OK) {
        song_list_free(&out);
        json_error(buf, (int)DS_ERR_MEMORY, "内存不足");
        return;
    }

    started = now_ms();
    if (strcmp(algo, "linear") == 0) {
        status = linear_prefix(sv, query, &out);
    } else {
        status = trie_prefix_search(sv->title_trie, query, &out);
        if (status == DS_OK) {
            status = trie_prefix_search(sv->artist_trie, query, &artist_hits);
        }
        if (status == DS_OK) {
            memset(sv->visited, 0, (size_t)sv->count);
            for (i = 0; i < artist_hits.count; i++) {
                Song *song = artist_hits.items[i];
                int slot = (int)(song - sv->songs);

                if (slot >= 0 && slot < sv->count && sv->visited[slot] == 0) {
                    sv->visited[slot] = 1;
                    if (song_list_push(&out, song) != DS_OK) {
                        status = DS_ERR_MEMORY;
                        break;
                    }
                }
            }
        }
        if (status == DS_OK && out.count > 1) {
            qsort(out.items, (size_t)out.count, sizeof(Song *), cmp_by_id_asc);
        }
    }
    took = now_ms() - started;

    if (status != DS_OK) {
        json_error(buf, (int)status, ds_status_message(status));
        song_list_free(&artist_hits);
        song_list_free(&out);
        return;
    }

    if (compare) {
        SongList base;

        if (song_list_init(&base) == DS_OK) {
            double base_start = now_ms();

            if (strcmp(algo, "linear") == 0) {
                (void)trie_prefix_search(sv->title_trie, query, &base);
            } else {
                (void)linear_prefix(sv, query, &base);
            }
            baseline = now_ms() - base_start;
            song_list_free(&base);
        }
    }

    json_raw(buf, "{\"q\":");
    json_string(buf, query);
    json_raw(buf, ",\"algo\":");
    json_string(buf, algo);
    json_raw(buf, ",\"total\":");
    json_int(buf, out.count);
    json_raw(buf, ",\"items\":");
    json_song_list(buf, &out, (int)limit);
    json_raw(buf, ",\"truncated\":");
    json_bool(buf, out.count > (int)limit);
    json_raw(buf, ",\"tookMs\":");
    json_double(buf, took, 4);
    if (compare) {
        json_raw(buf, ",\"baselineMs\":");
        json_double(buf, baseline, 4);
    }
    json_raw(buf, "}");

    song_list_free(&artist_hits);
    song_list_free(&out);
}

static void handle_topn(Server *sv, const Request *req, JsonBuf *buf)
{
    char key_text[32];
    char algo[TEXT_MAX];
    SortKey key;
    long n;
    SongList out;
    DsStatus status;
    double started;
    double took;
    double baseline = -1;
    int compare = query_has(req->query, "compare");

    if (!query_string(req->query, "key", key_text, sizeof(key_text))) {
        copy_text(key_text, sizeof(key_text), "duration");
    }
    if (!parse_sort_key(key_text, &key)) {
        json_error(buf, (int)DS_ERR_INVALID_ARG, "key 只支持 release_date 或 duration");
        return;
    }
    n = query_int(req->query, "n", 10);
    if (n <= 0) {
        json_error(buf, (int)DS_ERR_INVALID_ARG, "n 必须为正整数");
        return;
    }
    if (!query_string(req->query, "algo", algo, sizeof(algo))) {
        copy_text(algo, sizeof(algo), "heap");
    }

    if (song_list_init(&out) != DS_OK) {
        json_error(buf, (int)DS_ERR_MEMORY, "内存不足");
        return;
    }

    started = now_ms();
    if (strcmp(algo, "sort") == 0) {
        status = full_sort_top_n(sv->refs, sv->count, (int)n, key, &out);
    } else {
        status = heap_top_n(sv->refs, sv->count, (int)n, key, &out);
    }
    took = now_ms() - started;

    if (status != DS_OK) {
        json_error(buf, (int)status, ds_status_message(status));
        song_list_free(&out);
        return;
    }

    if (compare) {
        SongList base;

        if (song_list_init(&base) == DS_OK) {
            double base_start = now_ms();

            if (strcmp(algo, "sort") == 0) {
                (void)heap_top_n(sv->refs, sv->count, (int)n, key, &base);
            } else {
                (void)full_sort_top_n(sv->refs, sv->count, (int)n, key, &base);
            }
            baseline = now_ms() - base_start;
            song_list_free(&base);
        }
    }

    json_raw(buf, "{\"key\":");
    json_string(buf, csv_field_name[key == SORT_KEY_DURATION ? 1 : 0]);
    json_raw(buf, ",\"algo\":");
    json_string(buf, algo);
    json_raw(buf, ",\"n\":");
    json_int(buf, n);
    json_raw(buf, ",\"total\":");
    json_int(buf, out.count);
    json_raw(buf, ",\"items\":");
    json_song_list(buf, &out, out.count);
    json_raw(buf, ",\"tookMs\":");
    json_double(buf, took, 4);
    if (compare) {
        json_raw(buf, ",\"baselineMs\":");
        json_double(buf, baseline, 4);
    }
    json_raw(buf, "}");
    song_list_free(&out);
}

/* ---------- 业务处理：播放列表 ---------- */

static void handle_playlist_get(Server *sv, JsonBuf *buf)
{
    SongList out;
    DsStatus status;

    if (song_list_init(&out) != DS_OK) {
        json_error(buf, (int)DS_ERR_MEMORY, "内存不足");
        return;
    }
    status = playlist_traverse(sv->playlist, &out);
    if (status != DS_OK) {
        json_error(buf, (int)status, ds_status_message(status));
        song_list_free(&out);
        return;
    }

    json_raw(buf, "{\"count\":");
    json_int(buf, out.count);
    json_raw(buf, ",\"empty\":");
    json_bool(buf, playlist_is_empty(sv->playlist));
    json_raw(buf, ",\"items\":");
    json_song_list(buf, &out, out.count);
    json_raw(buf, "}");
    song_list_free(&out);
}

static void handle_playlist_post(Server *sv, const Request *req, JsonBuf *buf)
{
    char action[TEXT_MAX];
    long id = 0;
    long position = 0;
    Song *song;
    DsStatus status;

    if (!json_body_string(req->body, "action", action, sizeof(action))) {
        if (!query_string(req->query, "action", action, sizeof(action))) {
            copy_text(action, sizeof(action), "append");
        }
    }
    if (!json_body_int(req->body, "id", &id)) {
        id = query_int(req->query, "id", 0);
    }
    if (id <= 0) {
        json_error(buf, (int)DS_ERR_INVALID_ARG, "id 必须为正整数");
        return;
    }

    song = hash_find(sv->hash, (int)id);
    if (song == NULL) {
        json_error(buf, (int)DS_ERR_NOT_FOUND, "编号不存在");
        return;
    }

    if (strcmp(action, "insert") == 0) {
        if (!json_body_int(req->body, "position", &position)) {
            position = query_int(req->query, "position", 0);
        }
        status = playlist_insert_at(sv->playlist, (int)position, song);
    } else {
        status = playlist_push_back(sv->playlist, song);
    }

    if (status != DS_OK) {
        json_error(buf, (int)status, ds_status_message(status));
        return;
    }

    json_raw(buf, "{\"ok\":true,\"message\":");
    if (strcmp(action, "insert") == 0) {
        char message[TEXT_MAX + 64];

        snprintf(message, sizeof(message), "已插入《%s》到第 %ld 位", song->title, position);
        json_string(buf, message);
    } else {
        char message[TEXT_MAX + 64];

        snprintf(message, sizeof(message), "已追加《%s》到末尾", song->title);
        json_string(buf, message);
    }
    json_raw(buf, ",\"playlist\":");
    {
        SongList out;

        if (song_list_init(&out) == DS_OK) {
            (void)playlist_traverse(sv->playlist, &out);
            json_raw(buf, "{\"count\":");
            json_int(buf, out.count);
            json_raw(buf, ",\"items\":");
            json_song_list(buf, &out, out.count);
            json_raw(buf, "}");
            song_list_free(&out);
        } else {
            json_raw(buf, "null");
        }
    }
    json_raw(buf, "}");
}

static void handle_playlist_delete(Server *sv, const char *id_text, JsonBuf *buf)
{
    char message[TEXT_MAX + 64];
    DsStatus status;
    long id;

    if (id_text == NULL || id_text[0] == '\0') {
        playlist_destroy(sv->playlist);
        sv->playlist = playlist_create();
        if (sv->playlist == NULL) {
            json_error(buf, (int)DS_ERR_MEMORY, "内存不足");
            return;
        }
        json_raw(buf, "{\"ok\":true,\"message\":\"播放列表已清空\",\"count\":0}");
        return;
    }

    id = strtol(id_text, NULL, 10);
    if (id <= 0) {
        json_error(buf, (int)DS_ERR_INVALID_ARG, "编号必须是正整数");
        return;
    }

    status = playlist_remove_by_id(sv->playlist, (int)id);
    if (status != DS_OK) {
        json_error(buf, (int)status, ds_status_message(status));
        return;
    }

    snprintf(message, sizeof(message), "已从播放列表删除编号 %ld", id);
    json_raw(buf, "{\"ok\":true,\"message\":");
    json_string(buf, message);
    json_raw(buf, ",\"count\":");
    json_int(buf, playlist_size(sv->playlist));
    json_raw(buf, "}");
}

/* ---------- 业务处理：播放历史 ---------- */

static void handle_history_get(Server *sv, int include_current, JsonBuf *buf)
{
    int count = history_size(sv->history);
    Song **stack;
    Song *current;
    int i;

    stack = (Song **)malloc((size_t)(count > 0 ? count : 1) * sizeof(Song *));
    if (stack == NULL) {
        json_error(buf, (int)DS_ERR_MEMORY, "内存不足");
        return;
    }

    /* history 只暴露 peek/pop，这里按「全部弹出再逆序压回」取快照，语义不变。 */
    for (i = 0; i < count; i++) {
        Song *popped = NULL;

        if (history_pop(sv->history, &popped) != DS_OK) {
            break;
        }
        stack[i] = popped;
    }
    {
        int captured = i;

        for (i = captured - 1; i >= 0; i--) {
            (void)history_push(sv->history, stack[i]);
        }
        json_raw(buf, "{\"count\":");
        json_int(buf, captured);
        json_raw(buf, ",\"empty\":");
        json_bool(buf, history_is_empty(sv->history));
        json_raw(buf, ",\"items\":[");
        for (i = 0; i < captured; i++) {
            if (i > 0) {
                json_raw(buf, ",");
            }
            json_song(buf, stack[captured - 1 - i]);
        }
        json_raw(buf, "]");

        if (include_current) {
            current = history_peek(sv->history);
            json_raw(buf, ",\"current\":");
            json_song(buf, current);
        }
        json_raw(buf, "}");
    }

    free(stack);
}

static void handle_history_post(Server *sv, const Request *req, JsonBuf *buf)
{
    long id;
    Song *song;
    DsStatus status;

    if (!json_body_int(req->body, "id", &id)) {
        id = query_int(req->query, "id", 0);
    }
    if (id <= 0) {
        json_error(buf, (int)DS_ERR_INVALID_ARG, "id 必须为正整数");
        return;
    }

    song = hash_find(sv->hash, (int)id);
    if (song == NULL) {
        json_error(buf, (int)DS_ERR_NOT_FOUND, "编号不存在");
        return;
    }

    status = history_push(sv->history, song);
    if (status != DS_OK) {
        json_error(buf, (int)status, ds_status_message(status));
        return;
    }

    json_raw(buf, "{\"ok\":true,\"message\":");
    {
        char message[TEXT_MAX + 48];

        snprintf(message, sizeof(message), "正在播放《%s》", song->title);
        json_string(buf, message);
    }
    json_raw(buf, ",\"current\":");
    json_song(buf, song);
    json_raw(buf, ",\"count\":");
    json_int(buf, history_size(sv->history));
    json_raw(buf, "}");
}

static void handle_history_pop(Server *sv, JsonBuf *buf)
{
    Song *popped = NULL;
    Song *current;
    DsStatus status = history_pop(sv->history, &popped);

    if (status != DS_OK) {
        json_error(buf, (int)status, status == DS_ERR_EMPTY ? "播放历史已空，无法回退" : ds_status_message(status));
        return;
    }

    current = history_peek(sv->history);
    json_raw(buf, "{\"ok\":true,\"popped\":");
    json_song(buf, popped);
    json_raw(buf, ",\"current\":");
    json_song(buf, current);
    json_raw(buf, ",\"count\":");
    json_int(buf, history_size(sv->history));
    json_raw(buf, "}");
}

/* ---------- 业务处理：性能实证与实时基准 ---------- */

static void handle_perf(Server *sv, const Request *req, JsonBuf *buf)
{
    char scale[16];
    char path[768];
    FILE *file;
    char line[512];
    int first_row = 1;
    int header_skipped = 0;

    if (!query_string(req->query, "scale", scale, sizeof(scale))) {
        copy_text(scale, sizeof(scale), "10k");
    }
    if (strcmp(scale, "1k") != 0 && strcmp(scale, "10k") != 0
        && strcmp(scale, "100k") != 0) {
        json_error(buf, (int)DS_ERR_INVALID_ARG, "scale 只支持 1k / 10k / 100k");
        return;
    }

    snprintf(path, sizeof(path), "%s/perf_%s.csv", sv->results_dir, scale);
    file = fopen(path, "rb");
    if (file == NULL) {
        json_error(buf, (int)DS_ERR_IO, "性能数据文件不存在");
        return;
    }

    json_raw(buf, "{\"scale\":");
    json_string(buf, scale);
    json_raw(buf, ",\"items\":[");
    while (fgets(line, (int)sizeof(line), file) != NULL) {
        char case_name[64];
        char operation[64];
        int scale_value = 0;
        double avg_ms = 0;
        double memory_kb = 0;
        int repeat = 0;
        int seed = 0;

        if (!header_skipped) {
            header_skipped = 1;
            continue;
        }
        if (sscanf(line, "%63[^,],%d,%63[^,],%lf,%lf,%d,%d", case_name, &scale_value,
                   operation, &avg_ms, &memory_kb, &repeat, &seed)
            != 7) {
            continue;
        }
        if (!first_row) {
            json_raw(buf, ",");
        }
        first_row = 0;
        json_raw(buf, "{\"case\":");
        json_string(buf, case_name);
        json_raw(buf, ",\"scale\":");
        json_int(buf, scale_value);
        json_raw(buf, ",\"operation\":");
        json_string(buf, operation);
        json_raw(buf, ",\"avgMs\":");
        json_double(buf, avg_ms, 4);
        json_raw(buf, ",\"memoryKb\":");
        json_double(buf, memory_kb, 1);
        json_raw(buf, ",\"repeat\":");
        json_int(buf, repeat);
        json_raw(buf, "}");
    }
    fclose(file);
    json_raw(buf, "]}");
}

static void perf_row(JsonBuf *buf, int *first, const char *case_name, const char *operation,
                     double avg_ms, double memory_kb, int repeat, int scale)
{
    if (!*first) {
        json_raw(buf, ",");
    }
    *first = 0;
    json_raw(buf, "{\"case\":");
    json_string(buf, case_name);
    json_raw(buf, ",\"scale\":");
    json_int(buf, scale);
    json_raw(buf, ",\"operation\":");
    json_string(buf, operation);
    json_raw(buf, ",\"avgMs\":");
    json_double(buf, avg_ms, 5);
    json_raw(buf, ",\"memoryKb\":");
    json_double(buf, memory_kb, 1);
    json_raw(buf, ",\"repeat\":");
    json_int(buf, repeat);
    json_raw(buf, "}");
}

/* 在当前已加载的数据集上现场采集一组指标，供性能页实时展示。 */
static void handle_perf_live(Server *sv, JsonBuf *buf)
{
    const int samples = 200;
    const int repeat = 5;
    int i;
    int first = 1;
    int hits = 0;
    double started;
    double hash_ms;
    double linear_ms;
    double trie_ms = 0;
    double trie_linear_ms = 0;
    double avl_ms = 0;
    double avl_linear_ms = 0;
    double heap10 = 0;
    double sort10 = 0;
    double heap_all = 0;
    double sort_all = 0;
    double memory_kb;
    time_t stamp = time(NULL);
    struct tm local;
    char clock_text[32];

#ifdef _WIN32
    localtime_s(&local, &stamp);
#else
    local = *localtime(&stamp);
#endif
    strftime(clock_text, sizeof(clock_text), "%Y-%m-%d %H:%M:%S", &local);

    /* 编号查找：哈希 vs 线性 */
    started = now_ms();
    for (i = 0; i < samples; i++) {
        int index = (int)((long)i * sv->count / samples);

        if (hash_find(sv->hash, sv->refs[index]->id) != NULL) {
            hits++;
        }
    }
    hash_ms = (now_ms() - started) / (double)samples;

    started = now_ms();
    for (i = 0; i < samples; i++) {
        int index = (int)((long)i * sv->count / samples);

        (void)linear_find_id(sv, sv->refs[index]->id);
    }
    linear_ms = (now_ms() - started) / (double)samples;

    /* 前缀检索：Trie vs 线性 */
    for (i = 0; i < repeat; i++) {
        SongList out;

        if (song_list_init(&out) != DS_OK) {
            break;
        }
        started = now_ms();
        (void)trie_prefix_search(sv->title_trie, "爱情", &out);
        trie_ms += now_ms() - started;
        song_list_free(&out);

        if (song_list_init(&out) != DS_OK) {
            break;
        }
        started = now_ms();
        (void)linear_prefix(sv, "爱情", &out);
        trie_linear_ms += now_ms() - started;
        song_list_free(&out);
    }

    /* 区间筛选：窄区间，AVL vs 线性 */
    for (i = 0; i < repeat; i++) {
        SongList out;

        if (song_list_init(&out) != DS_OK) {
            break;
        }
        started = now_ms();
        (void)avl_range_query(sv->date_tree, 20250101, 20250131, &out);
        avl_ms += now_ms() - started;
        song_list_free(&out);

        if (song_list_init(&out) != DS_OK) {
            break;
        }
        started = now_ms();
        (void)linear_filter(sv, SORT_KEY_RELEASE_DATE, 20250101, 20250131, &out);
        avl_linear_ms += now_ms() - started;
        song_list_free(&out);
    }

    /* Top-N：取前 10 */
    for (i = 0; i < repeat; i++) {
        SongList out;

        if (song_list_init(&out) != DS_OK) {
            break;
        }
        started = now_ms();
        (void)heap_top_n(sv->refs, sv->count, 10, SORT_KEY_DURATION, &out);
        heap10 += now_ms() - started;
        song_list_free(&out);

        if (song_list_init(&out) != DS_OK) {
            break;
        }
        started = now_ms();
        (void)full_sort_top_n(sv->refs, sv->count, 10, SORT_KEY_DURATION, &out);
        sort10 += now_ms() - started;
        song_list_free(&out);
    }

    /* Top-N：取全部（单次即可，代价较大） */
    {
        SongList out;

        if (song_list_init(&out) == DS_OK) {
            started = now_ms();
            (void)heap_top_n(sv->refs, sv->count, sv->count, SORT_KEY_DURATION, &out);
            heap_all = now_ms() - started;
            song_list_free(&out);
        }
        if (song_list_init(&out) == DS_OK) {
            started = now_ms();
            (void)full_sort_top_n(sv->refs, sv->count, sv->count, SORT_KEY_DURATION, &out);
            sort_all = now_ms() - started;
            song_list_free(&out);
        }
    }

    memory_kb = (double)((size_t)sv->count * (sizeof(Song) + sizeof(Song *))) / 1024.0;

    json_raw(buf, "{\"dataset\":");
    json_string(buf, sv->dataset);
    json_raw(buf, ",\"count\":");
    json_int(buf, sv->count);
    json_raw(buf, ",\"at\":");
    json_string(buf, clock_text);
    json_raw(buf, ",\"loadMs\":");
    json_double(buf, sv->load_ms, 3);
    json_raw(buf, ",\"items\":[");

    perf_row(buf, &first, "load_csv", "song_store_load_csv", sv->load_ms, memory_kb, 1,
             sv->count);
    perf_row(buf, &first, "hash_vs_linear", "hash_find", hash_ms, memory_kb, samples,
             sv->count);
    perf_row(buf, &first, "hash_vs_linear", "linear_search", linear_ms, memory_kb, samples,
             sv->count);
    perf_row(buf, &first, "trie_vs_linear", "trie_prefix_search", trie_ms / repeat,
             memory_kb, repeat, sv->count);
    perf_row(buf, &first, "trie_vs_linear", "linear_prefix_match", trie_linear_ms / repeat,
             memory_kb, repeat, sv->count);
    perf_row(buf, &first, "avl_range_vs_linear", "avl_range_query", avl_ms / repeat,
             memory_kb, repeat, sv->count);
    perf_row(buf, &first, "avl_range_vs_linear", "linear_filter", avl_linear_ms / repeat,
             memory_kb, repeat, sv->count);
    perf_row(buf, &first, "topn_vs_fullsort", "heap_top_n_n10", heap10 / repeat,
             10.0 * (double)sizeof(Song *) / 1024.0, repeat, sv->count);
    perf_row(buf, &first, "topn_vs_fullsort", "full_sort_top_n_n10", sort10 / repeat,
             10.0 * (double)sizeof(Song *) / 1024.0, repeat, sv->count);
    perf_row(buf, &first, "topn_vs_fullsort", "heap_top_n_nall", heap_all,
             (double)sv->count * (double)sizeof(Song *) / 1024.0, 1, sv->count);
    perf_row(buf, &first, "topn_vs_fullsort", "full_sort_top_n_nall", sort_all,
             (double)sv->count * (double)sizeof(Song *) / 1024.0, 1, sv->count);

    json_raw(buf, "],\"hits\":");
    json_int(buf, hits);
    json_raw(buf, "}");
}

static void bench_result(JsonBuf *buf, int *first, const char *algo, const char *label,
                         double ms, int items)
{
    if (!*first) {
        json_raw(buf, ",");
    }
    *first = 0;
    json_raw(buf, "{\"algo\":");
    json_string(buf, algo);
    json_raw(buf, ",\"label\":");
    json_string(buf, label);
    json_raw(buf, ",\"avgMs\":");
    json_double(buf, ms, 5);
    json_raw(buf, ",\"items\":");
    json_int(buf, items);
    json_raw(buf, "}");
}

static void handle_bench(Server *sv, const Request *req, JsonBuf *buf)
{
    char type[32];
    int first = 1;

    if (!query_string(req->query, "type", type, sizeof(type))) {
        copy_text(type, sizeof(type), "lookup");
    }

    json_raw(buf, "{\"type\":");
    json_string(buf, type);
    json_raw(buf, ",\"count\":");
    json_int(buf, sv->count);
    json_raw(buf, ",\"results\":[");

    if (strcmp(type, "lookup") == 0) {
        long samples = query_int(req->query, "samples", 200);
        int hits = 0;
        double hash_start;
        double hash_ms;
        double linear_start;
        double linear_ms;
        int i;

        if (samples <= 0 || samples > 5000) {
            samples = 200;
        }
        hash_start = now_ms();
        for (i = 0; i < (int)samples; i++) {
            int index = (int)((long)i * sv->count / samples);

            if (hash_find(sv->hash, sv->refs[index]->id) != NULL) {
                hits++;
            }
        }
        hash_ms = (now_ms() - hash_start) / (double)samples;

        linear_start = now_ms();
        for (i = 0; i < (int)samples; i++) {
            int index = (int)((long)i * sv->count / samples);

            (void)linear_find_id(sv, sv->refs[index]->id);
        }
        linear_ms = (now_ms() - linear_start) / (double)samples;

        bench_result(buf, &first, "hash", "哈希表按编号查找", hash_ms, hits);
        bench_result(buf, &first, "linear", "线性扫描按编号查找", linear_ms, hits);
    } else if (strcmp(type, "range") == 0) {
        char key_text[32];
        SortKey key;
        long low;
        long high;
        long repeat = query_int(req->query, "repeat", 10);
        double avl_ms = 0;
        double linear_ms = 0;
        int i;
        int count = 0;

        if (!query_string(req->query, "key", key_text, sizeof(key_text))) {
            copy_text(key_text, sizeof(key_text), "release_date");
        }
        (void)parse_sort_key(key_text, &key);
        low = query_int(req->query, "low", 20250101);
        high = query_int(req->query, "high", 20250131);
        if (repeat <= 0 || repeat > 100) {
            repeat = 10;
        }

        for (i = 0; i < (int)repeat; i++) {
            SongList out;
            double started;

            if (song_list_init(&out) != DS_OK) {
                break;
            }
            started = now_ms();
            (void)avl_range_query(key == SORT_KEY_DURATION ? sv->dur_tree : sv->date_tree,
                                  (int)low, (int)high, &out);
            avl_ms += now_ms() - started;
            count = out.count;
            song_list_free(&out);

            if (song_list_init(&out) != DS_OK) {
                break;
            }
            started = now_ms();
            (void)linear_filter(sv, key, (int)low, (int)high, &out);
            linear_ms += now_ms() - started;
            song_list_free(&out);
        }

        bench_result(buf, &first, "avl", "AVL 区间查询", avl_ms / (double)repeat, count);
        bench_result(buf, &first, "linear", "线性区间过滤", linear_ms / (double)repeat,
                     count);
    } else if (strcmp(type, "prefix") == 0) {
        char text[TEXT_MAX];
        long repeat = query_int(req->query, "repeat", 10);
        double trie_ms = 0;
        double linear_ms = 0;
        int i;
        int count = 0;

        if (!query_string(req->query, "q", text, sizeof(text)) || text[0] == '\0') {
            copy_text(text, sizeof(text), "爱情");
        }
        if (repeat <= 0 || repeat > 50) {
            repeat = 10;
        }

        for (i = 0; i < (int)repeat; i++) {
            SongList out;
            SongList artist_hits;
            double started;

            if (song_list_init(&out) != DS_OK) {
                break;
            }
            if (song_list_init(&artist_hits) != DS_OK) {
                song_list_free(&out);
                break;
            }
            started = now_ms();
            (void)trie_prefix_search(sv->title_trie, text, &out);
            count = out.count;
            (void)trie_prefix_search(sv->artist_trie, text, &artist_hits);
            count += artist_hits.count;
            trie_ms += now_ms() - started;
            song_list_free(&artist_hits);
            song_list_free(&out);

            if (song_list_init(&out) != DS_OK) {
                break;
            }
            started = now_ms();
            (void)linear_prefix(sv, text, &out);
            linear_ms += now_ms() - started;
            song_list_free(&out);
        }

        bench_result(buf, &first, "trie", "Trie 前缀检索", trie_ms / (double)repeat, count);
        bench_result(buf, &first, "linear", "线性前缀匹配", linear_ms / (double)repeat,
                     count);
    } else if (strcmp(type, "topn") == 0) {
        char key_text[32];
        SortKey key;
        long n = query_int(req->query, "n", 10);
        long repeat = query_int(req->query, "repeat", 10);
        double heap_ms = 0;
        double sort_ms = 0;
        int i;
        int count = 0;

        if (!query_string(req->query, "key", key_text, sizeof(key_text))) {
            copy_text(key_text, sizeof(key_text), "duration");
        }
        (void)parse_sort_key(key_text, &key);
        if (n <= 0 || n > sv->count) {
            n = (sv->count < 10) ? sv->count : 10;
        }
        if (repeat <= 0 || repeat > 50) {
            repeat = 10;
        }

        for (i = 0; i < (int)repeat; i++) {
            SongList out;
            double started;

            if (song_list_init(&out) != DS_OK) {
                break;
            }
            started = now_ms();
            (void)heap_top_n(sv->refs, sv->count, (int)n, key, &out);
            heap_ms += now_ms() - started;
            count = out.count;
            song_list_free(&out);

            if (song_list_init(&out) != DS_OK) {
                break;
            }
            started = now_ms();
            (void)full_sort_top_n(sv->refs, sv->count, (int)n, key, &out);
            sort_ms += now_ms() - started;
            song_list_free(&out);
        }

        bench_result(buf, &first, "heap", "小顶堆 Top-N", heap_ms / (double)repeat, count);
        bench_result(buf, &first, "sort", "全排序取 Top-N", sort_ms / (double)repeat,
                     count);
    } else {
        json_reset(buf);
        json_error(buf, (int)DS_ERR_INVALID_ARG, "type 只支持 lookup / range / prefix / topn");
        return;
    }

    json_raw(buf, "]}");
}

/* ---------- 业务处理：接口目录 ---------- */

static void handle_openapi(JsonBuf *buf)
{
    static const struct {
        const char *method;
        const char *path;
        const char *module;
        const char *desc;
    } endpoints[] = {
        {"GET", "/api/health", "Server", "存活检查"},
        {"GET", "/api/meta", "Server", "曲库规模、加载耗时、六个索引的规模快照"},
        {"GET", "/api/datasets", "song_store_load_csv", "列举 data/ 下可切换的 CSV 数据集"},
        {"POST", "/api/datasets/activate", "song_store_load_csv", "切换数据集并重建全部索引"},
        {"GET", "/api/songs", "SongList", "分页浏览曲库，支持关键词、排序与倒序"},
        {"GET", "/api/songs/{id}", "hash_find", "按编号精确查询（哈希表）"},
        {"DELETE", "/api/hash/probe/{id}", "hash_remove + hash_insert", "摘链后原位回插的哈希探针"},
        {"GET", "/api/avl/find", "avl_find", "按 (字段值, 编号) 复合键查找（AVL）"},
        {"GET", "/api/range", "avl_range_query", "闭区间筛选，结果按字段值升序"},
        {"GET", "/api/prefix", "trie_prefix_search", "歌名/歌手前缀检索（Trie）"},
        {"GET", "/api/topn", "heap_top_n / full_sort_top_n", "按字段取前 N 名"},
        {"GET", "/api/playlist", "playlist_traverse", "查看播放列表"},
        {"POST", "/api/playlist", "playlist_push_back / playlist_insert_at", "追加或按位置插入"},
        {"DELETE", "/api/playlist/{id}", "playlist_remove_by_id", "按编号删除一首"},
        {"DELETE", "/api/playlist", "playlist_destroy / playlist_create", "清空播放列表"},
        {"GET", "/api/history", "history_pop / history_push", "播放历史快照（弹出后原序压回）"},
        {"GET", "/api/history/current", "history_peek", "当前播放"},
        {"POST", "/api/history", "history_push", "播放一首（压栈）"},
        {"DELETE", "/api/history", "history_pop", "回退上一首（弹栈）"},
        {"GET", "/api/perf", "perf_*.csv", "读取三档规模实测数据"},
        {"GET", "/api/perf/live", "当前数据集现场采集", "对已加载曲库实时跑一组基准"},
        {"GET", "/api/bench", "hash_find / avl_range_query 等", "实时对比索引与线性基线"},
        {"GET", "/api/music/resolve", "酷我候选轮换 + 酷狗兜底", "按歌名/歌手解析在线音频地址"},
        {"GET", "/api/music/cover", "酷我专辑图字段", "按歌名/歌手取专辑封面直链"},
        {"GET", "/api/music/lyric", "网易云搜索 + 歌词接口", "按歌名/歌手取 LRC 歌词"}
    };
    static const struct {
        const char *id;
        const char *name;
        const char *file;
        const char *owner;
        const char *functions;
    } modules[] = {
        {"M1", "AVL 平衡二叉搜索树", "src/avl.c", "利亿林",
         "avl_create, avl_destroy, avl_insert, avl_find, avl_range_query, avl_size"},
        {"M2", "链地址法哈希表", "src/hash_table.c", "白意帆",
         "hash_create, hash_destroy, hash_insert, hash_find, hash_remove, hash_size"},
        {"M3", "Trie 前缀检索", "src/trie.c", "王傲寒",
         "trie_create, trie_destroy, trie_insert, trie_prefix_search, trie_node_count"},
        {"M4", "二叉堆与 Top-N", "src/heap.c", "黎微微",
         "heap_create, heap_destroy, heap_push, heap_pop, heap_top_n, full_sort_top_n"},
        {"M5", "双向链表播放列表", "src/playlist.c", "马铭彗",
         "playlist_create, playlist_destroy, playlist_push_back, playlist_insert_at, "
         "playlist_remove_by_id, playlist_traverse, playlist_size, playlist_is_empty"},
        {"M6", "顺序栈播放历史", "src/history.c", "黄红艳",
         "history_create, history_destroy, history_push, history_pop, history_peek, "
         "history_size, history_is_empty"}
    };
    size_t i;

    json_raw(buf, "{\"endpoints\":[");
    for (i = 0; i < sizeof(endpoints) / sizeof(endpoints[0]); i++) {
        if (i > 0) {
            json_raw(buf, ",");
        }
        json_raw(buf, "{\"method\":");
        json_string(buf, endpoints[i].method);
        json_raw(buf, ",\"path\":");
        json_string(buf, endpoints[i].path);
        json_raw(buf, ",\"module\":");
        json_string(buf, endpoints[i].module);
        json_raw(buf, ",\"desc\":");
        json_string(buf, endpoints[i].desc);
        json_raw(buf, "}");
    }
    json_raw(buf, "],\"modules\":[");
    for (i = 0; i < sizeof(modules) / sizeof(modules[0]); i++) {
        if (i > 0) {
            json_raw(buf, ",");
        }
        json_raw(buf, "{\"id\":");
        json_string(buf, modules[i].id);
        json_raw(buf, ",\"name\":");
        json_string(buf, modules[i].name);
        json_raw(buf, ",\"file\":");
        json_string(buf, modules[i].file);
        json_raw(buf, ",\"owner\":");
        json_string(buf, modules[i].owner);
        json_raw(buf, ",\"functions\":");
        json_string(buf, modules[i].functions);
        json_raw(buf, "}");
    }
    json_raw(buf, "]}");
}

/* ---------- HTTP 收发 ---------- */

static void send_all(socket_handle fd, const char *data, size_t len)
{
    size_t sent = 0;

    while (sent < len) {
        int chunk = send(fd, data + sent, (int)(len - sent), 0);

        if (chunk <= 0) {
            return;
        }
        sent += (size_t)chunk;
    }
}

/* ---------- 在线音频解析：最小 HTTP 客户端 + 酷我接口 ---------- */

typedef struct {
    char host[REMOTE_HOST_MAX];
    char path[REMOTE_PATH_MAX];
    int port;
} RemoteUrl;

typedef struct {
    char *data;
    size_t len;
    size_t cap;
} NetBuf;

static int net_reserve(NetBuf *buf, size_t extra)
{
    size_t need = buf->len + extra + 1;
    size_t cap;
    char *grown;

    if (need <= buf->cap) {
        return 1;
    }

    cap = (buf->cap > 0) ? buf->cap : 1024;
    while (cap < need) {
        cap *= 2;
    }

    grown = (char *)realloc(buf->data, cap);
    if (grown == NULL) {
        return 0;
    }
    buf->data = grown;
    buf->cap = cap;
    return 1;
}

static int net_append(NetBuf *buf, const char *data, size_t len)
{
    if (!net_reserve(buf, len)) {
        return 0;
    }
    memcpy(buf->data + buf->len, data, len);
    buf->len += len;
    buf->data[buf->len] = '\0';
    return 1;
}

static void net_free(NetBuf *buf)
{
    if (buf == NULL) {
        return;
    }
    free(buf->data);
    buf->data = NULL;
    buf->len = 0;
    buf->cap = 0;
}

/* 只识别 http://主机[:端口]/路径，https 交给前端直接用返回的地址。 */
static int remote_url_parse(const char *url, RemoteUrl *out)
{
    const char *host_begin;
    const char *path_begin;
    const char *colon;
    size_t host_len;

    if (url == NULL || out == NULL || strncmp(url, "http://", 7) != 0) {
        return 0;
    }

    host_begin = url + 7;
    path_begin = strchr(host_begin, '/');
    if (path_begin == NULL) {
        path_begin = host_begin + strlen(host_begin);
    }

    out->port = 80;
    colon = (const char *)memchr(host_begin, ':', (size_t)(path_begin - host_begin));
    host_len = (colon != NULL) ? (size_t)(colon - host_begin)
                               : (size_t)(path_begin - host_begin);
    if (host_len == 0 || host_len + 1 > sizeof(out->host)) {
        return 0;
    }
    memcpy(out->host, host_begin, host_len);
    out->host[host_len] = '\0';

    if (colon != NULL) {
        long port = strtol(colon + 1, NULL, 10);

        if (port > 0 && port <= 65535) {
            out->port = (int)port;
        }
    }

    copy_text(out->path, sizeof(out->path), (*path_begin != '\0') ? path_begin : "/");
    return 1;
}

static int ci_equal(const char *text, const char *pattern, size_t len)
{
    size_t i;

    for (i = 0; i < len; i++) {
        if (tolower((unsigned char)text[i]) != tolower((unsigned char)pattern[i])) {
            return 0;
        }
    }
    return 1;
}

static const char *ci_find(const char *begin, const char *end, const char *pattern)
{
    size_t len = strlen(pattern);
    const char *cursor;

    if (len == 0 || (size_t)(end - begin) < len) {
        return NULL;
    }
    for (cursor = begin; cursor + len <= end; cursor++) {
        if (ci_equal(cursor, pattern, len)) {
            return cursor;
        }
    }
    return NULL;
}

static void set_socket_timeout(socket_handle fd, int milliseconds)
{
#ifdef _WIN32
    DWORD value = (DWORD)milliseconds;

    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, (const char *)&value, sizeof(value));
    setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, (const char *)&value, sizeof(value));
#else
    struct timeval tv;

    tv.tv_sec = milliseconds / 1000;
    tv.tv_usec = (milliseconds % 1000) * 1000;
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
    setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));
#endif
}

static int decode_chunked(const char *body, size_t len, NetBuf *out)
{
    size_t pos = 0;

    while (pos < len) {
        char size_text[32];
        size_t digits = 0;
        size_t size;
        size_t start;

        while (pos < len && digits + 1 < sizeof(size_text)
               && isxdigit((unsigned char)body[pos])) {
            size_text[digits++] = body[pos++];
        }
        size_text[digits] = '\0';
        if (digits == 0) {
            return 0;
        }
        size = (size_t)strtoul(size_text, NULL, 16);

        /* 跳过块头剩余部分（分号扩展）与 CRLF。 */
        while (pos + 1 < len && (body[pos] != '\r' || body[pos + 1] != '\n')) {
            pos++;
        }
        pos += 2;

        if (size == 0) {
            break;
        }
        start = pos;
        if (start >= len) {
            break;
        }
        if (start + size > len) {
            size = len - start;
        }
        if (!net_append(out, body + start, size)) {
            return 0;
        }
        pos = start + size + 2;
    }
    return 1;
}

static int decode_response(const NetBuf *raw, NetBuf *out)
{
    const char *text = raw->data;
    const char *status_space;
    const char *header_end;
    const char *body;
    size_t body_len;

    if (text == NULL || raw->len < 12 || strncmp(text, "HTTP/1.", 7) != 0) {
        return 0;
    }
    status_space = strchr(text, ' ');
    if (status_space == NULL || strtol(status_space + 1, NULL, 10) != 200L) {
        return 0;
    }
    header_end = strstr(text, "\r\n\r\n");
    if (header_end == NULL) {
        return 0;
    }

    body = header_end + 4;
    body_len = raw->len - (size_t)(body - text);

    if (ci_find(text, header_end, "transfer-encoding:") != NULL
        && ci_find(text, header_end, "chunked") != NULL) {
        return decode_chunked(body, body_len, out);
    }

    {
        const char *header = ci_find(text, header_end, "content-length:");

        if (header != NULL) {
            long length = strtol(header + strlen("content-length:"), NULL, 10);

            if (length >= 0 && (size_t)length < body_len) {
                body_len = (size_t)length;
            }
        }
    }

    return net_append(out, body, body_len);
}

/* 发起一次 GET，读到连接关闭；成功时 out 为解好的响应体。 */
static int http_fetch(const char *url, NetBuf *out)
{
    RemoteUrl remote;
    struct addrinfo hints;
    struct addrinfo *info = NULL;
    struct addrinfo *cursor;
    socket_handle fd = INVALID_SOCKET_HANDLE;
    char port_text[16];
    char request[REMOTE_PATH_MAX + 256];
    char chunk[4096];
    NetBuf raw;
    int request_len;
    int connected = 0;
    int ok;

    if (out == NULL || !remote_url_parse(url, &remote)) {
        return 0;
    }

    snprintf(port_text, sizeof(port_text), "%d", remote.port);
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    if (getaddrinfo(remote.host, port_text, &hints, &info) != 0) {
        return 0;
    }

    for (cursor = info; cursor != NULL; cursor = cursor->ai_next) {
        fd = socket(cursor->ai_family, cursor->ai_socktype, cursor->ai_protocol);
        if (fd == INVALID_SOCKET_HANDLE) {
            continue;
        }
        set_socket_timeout(fd, REMOTE_TIMEOUT_MS);
        if (connect(fd, cursor->ai_addr, (int)cursor->ai_addrlen) == 0) {
            connected = 1;
            break;
        }
        closesocket(fd);
        fd = INVALID_SOCKET_HANDLE;
    }
    freeaddrinfo(info);
    if (!connected) {
        return 0;
    }

    request_len = snprintf(request, sizeof(request),
                           "GET %s HTTP/1.1\r\n"
                           "Host: %s\r\n"
                           "User-Agent: Mozilla/5.0\r\n"
                           "Accept: */*\r\n"
                           "Connection: close\r\n\r\n",
                           remote.path, remote.host);
    if (request_len <= 0 || (size_t)request_len >= sizeof(request)) {
        closesocket(fd);
        return 0;
    }
    send_all(fd, request, (size_t)request_len);

    memset(&raw, 0, sizeof(raw));
    for (;;) {
        int got = recv(fd, chunk, (int)sizeof(chunk), 0);

        if (got <= 0) {
            break;
        }
        if (raw.len + (size_t)got > REMOTE_BODY_MAX) {
            break;
        }
        if (!net_append(&raw, chunk, (size_t)got)) {
            net_free(&raw);
            closesocket(fd);
            return 0;
        }
    }
    closesocket(fd);

    ok = decode_response(&raw, out);
    net_free(&raw);
    return ok;
}

static void url_encode(const char *src, char *dst, size_t size)
{
    static const char hex[] = "0123456789ABCDEF";
    size_t used = 0;

    while (*src != '\0' && used + 4 < size) {
        unsigned char ch = (unsigned char)*src++;

        if (isalnum(ch) || ch == '-' || ch == '_' || ch == '.' || ch == '~') {
            dst[used++] = (char)ch;
        } else {
            dst[used++] = '%';
            dst[used++] = hex[(ch >> 4) & 0x0F];
            dst[used++] = hex[ch & 0x0F];
        }
    }
    dst[used] = '\0';
}

static void trim_text(char *text)
{
    size_t len;
    size_t begin = 0;

    if (text == NULL) {
        return;
    }
    len = strlen(text);
    while (begin < len && isspace((unsigned char)text[begin])) {
        begin++;
    }
    while (len > begin && isspace((unsigned char)text[len - 1])) {
        len--;
    }
    if (begin > 0) {
        memmove(text, text + begin, len - begin);
    }
    text[len - begin] = '\0';
}

#define MUSIC_RID_MAX 32
#define MUSIC_HASH_MAX 40
#define MUSIC_URL_MAX 2048
#define KUWO_CANDIDATE_MAX 20
#define KUGOU_CANDIDATE_MAX 6

/* 从 JSON 文本里依次取 "键":"值"，游标推进到本次取值之后。 */
static int next_json_text(const char *body, size_t *offset, const char *marker,
                          char *out, size_t size)
{
    const char *begin;
    const char *end;
    size_t len;

    if (body == NULL || offset == NULL || out == NULL || marker == NULL) {
        return 0;
    }
    begin = strstr(body + *offset, marker);
    if (begin == NULL) {
        return 0;
    }
    begin += strlen(marker);
    end = strchr(begin, '"');
    if (end == NULL) {
        return 0;
    }
    len = (size_t)(end - begin);
    *offset = (size_t)(end - body) + 1;
    if (len == 0 || len + 1 > size) {
        return 0;
    }
    memcpy(out, begin, len);
    out[len] = '\0';
    return 1;
}

/* JSON 里的转义斜杠 "\\/" 还原成 "/"。 */
static void unescape_slashes(char *text)
{
    char *src = text;
    char *dst = text;

    while (*src != '\0') {
        if (src[0] == '\\' && src[1] == '/') {
            *dst++ = '/';
            src += 2;
        } else {
            *dst++ = *src++;
        }
    }
    *dst = '\0';
}

/* 酷我搜索：拿到一串候选 rid，后续逐个试，避免第一首只有试听片段。 */
static int kuwo_search(const char *encoded, char (*rids)[MUSIC_RID_MAX], int max)
{
    char api_url[REMOTE_PATH_MAX + 256];
    NetBuf body;
    size_t offset = 0;
    int count = 0;

    memset(&body, 0, sizeof(body));
    snprintf(api_url, sizeof(api_url),
             "http://search.kuwo.cn/r.s?client=kt&all=%s&pn=0&rn=%d&uid=794762570"
             "&ver=kwplayer_ar_9.2.2.1&vipver=1&show_copyright_off=1&newver=1"
             "&ft=music&encoding=utf8&rformat=json&vermerge=1&mobi=1",
             encoded, max);
    if (!http_fetch(api_url, &body) || body.data == NULL) {
        net_free(&body);
        return 0;
    }
    while (count < max
           && next_json_text(body.data, &offset, "\"MUSICRID\":\"", rids[count],
                             MUSIC_RID_MAX)) {
        count++;
    }
    net_free(&body);
    return count;
}

/* 酷我：rid 换 mp3 地址。 */
static int kuwo_play_url(const char *rid, char *out, size_t size)
{
    char api_url[512];
    NetBuf body;

    memset(&body, 0, sizeof(body));
    snprintf(api_url, sizeof(api_url),
             "http://antiserver.kuwo.cn/anti.s?type=convert_url&rid=%s&format=mp3"
             "&response=url",
             rid);
    if (!http_fetch(api_url, &body) || body.data == NULL) {
        net_free(&body);
        return 0;
    }
    trim_text(body.data);
    if (strncmp(body.data, "http", 4) != 0) {
        net_free(&body);
        return 0;
    }
    copy_text(out, size, body.data);
    net_free(&body);
    return 1;
}

/* 酷狗搜索：取候选 hash，酷我的候选全是试听时再换这个源。 */
static int kugou_search(const char *encoded, char (*hashes)[MUSIC_HASH_MAX], int max)
{
    char api_url[REMOTE_PATH_MAX + 256];
    NetBuf body;
    size_t offset = 0;
    int count = 0;

    memset(&body, 0, sizeof(body));
    snprintf(api_url, sizeof(api_url),
             "http://mobilecdn.kugou.com/api/v3/search/song?format=json&keyword=%s"
             "&page=1&pagesize=%d&showtype=1",
             encoded, max);
    if (!http_fetch(api_url, &body) || body.data == NULL) {
        net_free(&body);
        return 0;
    }
    while (count < max
           && next_json_text(body.data, &offset, "\"hash\":\"", hashes[count],
                             MUSIC_HASH_MAX)) {
        count++;
    }
    net_free(&body);
    return count;
}

/* 酷狗：hash 换播放地址，付费曲目没有 url 字段。 */
static int kugou_play_url(const char *hash, char *out, size_t size)
{
    char api_url[512];
    NetBuf body;
    size_t offset = 0;

    memset(&body, 0, sizeof(body));
    snprintf(api_url, sizeof(api_url),
             "http://m.kugou.com/app/i/getSongInfo.php?cmd=playInfo&hash=%s", hash);
    if (!http_fetch(api_url, &body) || body.data == NULL) {
        net_free(&body);
        return 0;
    }
    out[0] = '\0';
    next_json_text(body.data, &offset, "\"url\":\"", out, size);
    net_free(&body);
    unescape_slashes(out);
    return strncmp(out, "http", 4) == 0;
}

static void music_fail(JsonBuf *buf, const char *message)
{
    json_reset(buf);
    json_raw(buf, "{\"ok\":false,\"message\":");
    json_string(buf, message);
    json_raw(buf, "}");
}

/*
 * GET /api/music/resolve?title=&artist=
 * 多音源依次尝试：酷我候选里挑完整音频（试听地址路径带 /nf/），
 * 都只有试听时换酷狗，实在不行才退回试听片段。
 */
static void handle_music_resolve(const Request *req, JsonBuf *buf)
{
    char title[TEXT_MAX];
    char artist[TEXT_MAX];
    char keyword[TEXT_MAX * 2];
    char encoded[TEXT_MAX * 6];
    char rids[KUWO_CANDIDATE_MAX][MUSIC_RID_MAX];
    char hashes[KUGOU_CANDIDATE_MAX][MUSIC_HASH_MAX];
    char pick_id[MUSIC_HASH_MAX];
    char play_url[MUSIC_URL_MAX];
    char preview_url[MUSIC_URL_MAX];
    const char *source = "kuwo";
    int preview = 0;
    int found = 0;
    int count;
    int i;

    title[0] = '\0';
    artist[0] = '\0';
    play_url[0] = '\0';
    preview_url[0] = '\0';
    pick_id[0] = '\0';
    query_string(req->query, "title", title, sizeof(title));
    query_string(req->query, "artist", artist, sizeof(artist));
    if (title[0] == '\0' && artist[0] == '\0') {
        music_fail(buf, "缺少 title 或 artist 参数");
        return;
    }

    if (title[0] == '\0') {
        copy_text(keyword, sizeof(keyword), artist);
    } else if (artist[0] == '\0') {
        copy_text(keyword, sizeof(keyword), title);
    } else {
        snprintf(keyword, sizeof(keyword), "%s %s", title, artist);
    }
    url_encode(keyword, encoded, sizeof(encoded));

    count = kuwo_search(encoded, rids, KUWO_CANDIDATE_MAX);
    for (i = 0; i < count && !found; i++) {
        if (!kuwo_play_url(rids[i], play_url, sizeof(play_url))) {
            continue;
        }
        if (strstr(play_url, "/nf/") != NULL || strstr(play_url, "/lx/") != NULL) {
            /* /nf/ 是试听片段、/lx/ 是铃声：先留作兜底，继续找完整音频 */
            if (preview_url[0] == '\0') {
                copy_text(preview_url, sizeof(preview_url), play_url);
            }
            continue;
        }
        copy_text(pick_id, sizeof(pick_id), rids[i]);
        found = 1;
    }

    if (!found) {
        count = kugou_search(encoded, hashes, KUGOU_CANDIDATE_MAX);
        for (i = 0; i < count && !found; i++) {
            if (kugou_play_url(hashes[i], play_url, sizeof(play_url))) {
                copy_text(pick_id, sizeof(pick_id), hashes[i]);
                source = "kugou";
                found = 1;
            }
        }
    }

    if (!found) {
        if (preview_url[0] == '\0') {
            music_fail(buf, "没有找到可播放的音源");
            return;
        }
        copy_text(play_url, sizeof(play_url), preview_url);
        preview = 1;
    }

    json_raw(buf, "{\"ok\":true,\"source\":");
    json_string(buf, source);
    json_raw(buf, ",\"preview\":");
    json_raw(buf, preview ? "true" : "false");
    json_raw(buf, ",\"rid\":");
    json_string(buf, pick_id);
    json_raw(buf, ",\"url\":");
    json_string(buf, play_url);
    json_raw(buf, ",\"title\":");
    json_string(buf, title);
    json_raw(buf, ",\"artist\":");
    json_string(buf, artist);
    json_raw(buf, "}");
}

/* 按 marker 取一个 JSON 字符串值，并把 \n、\" 等转义还原（歌词里必然出现）。 */
static int next_json_escaped(const char *body, size_t *offset, const char *marker,
                             char *out, size_t size)
{
    const char *p;
    size_t used = 0;

    if (body == NULL || offset == NULL || out == NULL || size < 2) {
        return 0;
    }
    p = strstr(body + *offset, marker);
    if (p == NULL) {
        return 0;
    }
    p += strlen(marker);

    while (*p != '\0' && *p != '"') {
        if (used + 1 >= size) {
            return 0;
        }
        if (*p == '\\' && p[1] != '\0') {
            p++;
            if (*p == 'n') {
                out[used++] = '\n';
            } else if (*p == 'r') {
                out[used++] = '\r';
            } else if (*p == 't') {
                out[used++] = '\t';
            } else if (*p == 'u') {
                /* \uXXXX：两个接口都返回原始 UTF-8，跳过转义即可 */
                p++;
                p += 4;
                continue;
            } else {
                out[used++] = *p;
            }
            p++;
            continue;
        }
        out[used++] = *p++;
    }
    if (*p != '"') {
        return 0;
    }
    out[used] = '\0';
    *offset = (size_t)(p - body) + 1;
    return used > 0;
}

/* 酷我搜索结果里的指定字段，例如封面相对路径 web_albumpic_short。 */
static int kuwo_field(const char *encoded, const char *marker, char *out, size_t size)
{
    char api_url[REMOTE_PATH_MAX + 256];
    NetBuf body;
    size_t offset = 0;
    int ok;

    memset(&body, 0, sizeof(body));
    snprintf(api_url, sizeof(api_url),
             "http://search.kuwo.cn/r.s?client=kt&all=%s&pn=0&rn=3&uid=794762570"
             "&ver=kwplayer_ar_9.2.2.1&vipver=1&show_copyright_off=1&newver=1"
             "&ft=music&encoding=utf8&rformat=json&vermerge=1&mobi=1",
             encoded);
    if (!http_fetch(api_url, &body) || body.data == NULL) {
        net_free(&body);
        return 0;
    }
    ok = next_json_escaped(body.data, &offset, marker, out, size);
    net_free(&body);
    return ok;
}

/* GET /api/music/cover?title=&artist=：返回专辑封面直链，由浏览器直接加载。 */
static void handle_music_cover(const Request *req, JsonBuf *buf)
{
    char title[TEXT_MAX];
    char artist[TEXT_MAX];
    char keyword[TEXT_MAX * 2];
    char encoded[TEXT_MAX * 6];
    char short_path[TEXT_MAX];
    char cover[MUSIC_URL_MAX];
    const char *tail;

    title[0] = '\0';
    artist[0] = '\0';
    query_string(req->query, "title", title, sizeof(title));
    query_string(req->query, "artist", artist, sizeof(artist));
    if (title[0] == '\0' && artist[0] == '\0') {
        music_fail(buf, "缺少 title 或 artist 参数");
        return;
    }

    if (title[0] == '\0') {
        copy_text(keyword, sizeof(keyword), artist);
    } else if (artist[0] == '\0') {
        copy_text(keyword, sizeof(keyword), title);
    } else {
        snprintf(keyword, sizeof(keyword), "%s %s", title, artist);
    }
    url_encode(keyword, encoded, sizeof(encoded));

    short_path[0] = '\0';
    if (!kuwo_field(encoded, "\"web_albumpic_short\":\"", short_path, sizeof(short_path))) {
        music_fail(buf, "没有找到封面");
        return;
    }
    /* 字段形如 120/s4s0/93/1794217775.jpg，去掉尺寸前缀后换成 500 尺寸 */
    tail = strchr(short_path, '/');
    if (tail == NULL || tail[1] == '\0') {
        music_fail(buf, "没有找到封面");
        return;
    }
    snprintf(cover, sizeof(cover), "https://img1.kuwo.cn/star/albumcover/500/%s", tail + 1);

    json_raw(buf, "{\"ok\":true,\"cover\":");
    json_string(buf, cover);
    json_raw(buf, "}");
}

/* 网易云搜索：取前几个候选 id（结果里第一个 id 往往是专辑，所以要多试几个）。 */
static int netease_ids(const char *encoded, int *ids, int max)
{
    char api_url[REMOTE_PATH_MAX + 256];
    NetBuf body;
    const char *songs;
    size_t offset = 0;
    char text[32];
    int count = 0;

    memset(&body, 0, sizeof(body));
    snprintf(api_url, sizeof(api_url),
             "http://music.163.com/api/search/get/web?s=%s&type=1&limit=3&offset=0",
             encoded);
    if (!http_fetch(api_url, &body) || body.data == NULL) {
        net_free(&body);
        return 0;
    }

    songs = strstr(body.data, "\"songs\":[");
    if (songs != NULL) {
        offset = (size_t)(songs - body.data);
        while (count < max
               && next_json_text(body.data, &offset, "\"id\":", text, sizeof(text))) {
            ids[count++] = (int)strtol(text, NULL, 10);
        }
    }
    net_free(&body);
    return count;
}

static int netease_lyric(int id, char *out, size_t size)
{
    char api_url[512];
    NetBuf body;
    size_t offset = 0;

    memset(&body, 0, sizeof(body));
    snprintf(api_url, sizeof(api_url),
             "http://music.163.com/api/song/lyric?os=pc&id=%d&lv=-1&kv=-1&tv=-1", id);
    if (!http_fetch(api_url, &body) || body.data == NULL) {
        net_free(&body);
        return 0;
    }
    out[0] = '\0';
    next_json_escaped(body.data, &offset, "\"lyric\":\"", out, size);
    net_free(&body);
    /* 网易云对无版权/纯音乐返回 "[00:00.00]暂无歌词"，这种要当作没有，好换下一个候选；
       没有时间轴的纯文本歌词也接受，前端会按静态文本展示 */
    if (out[0] == '\0' || strstr(out, "暂无歌词") != NULL) {
        return 0;
    }
    return 1;
}

/* GET /api/music/lyric?title=&artist=：返回 LRC 文本，前端逐行解析高亮。 */
static void handle_music_lyric(const Request *req, JsonBuf *buf)
{
    char title[TEXT_MAX];
    char artist[TEXT_MAX];
    char keyword[TEXT_MAX * 2];
    char encoded[TEXT_MAX * 6];
    char lyric[8192];
    int ids[6];
    int count;
    int i;

    title[0] = '\0';
    artist[0] = '\0';
    query_string(req->query, "title", title, sizeof(title));
    query_string(req->query, "artist", artist, sizeof(artist));
    if (title[0] == '\0' && artist[0] == '\0') {
        music_fail(buf, "缺少 title 或 artist 参数");
        return;
    }

    if (title[0] == '\0') {
        copy_text(keyword, sizeof(keyword), artist);
    } else if (artist[0] == '\0') {
        copy_text(keyword, sizeof(keyword), title);
    } else {
        snprintf(keyword, sizeof(keyword), "%s %s", title, artist);
    }
    url_encode(keyword, encoded, sizeof(encoded));

    count = netease_ids(encoded, ids, 6);
    for (i = 0; i < count; i++) {
        if (netease_lyric(ids[i], lyric, sizeof(lyric))) {
            json_raw(buf, "{\"ok\":true,\"lyric\":");
            json_string(buf, lyric);
            json_raw(buf, "}");
            return;
        }
    }
    music_fail(buf, "暂无歌词");
}

static const char *status_text(int status)
{
    switch (status) {
    case 200:
        return "OK";
    case 204:
        return "No Content";
    case 400:
        return "Bad Request";
    case 404:
        return "Not Found";
    case 405:
        return "Method Not Allowed";
    case 500:
        return "Internal Server Error";
    default:
        return "OK";
    }
}

static void send_payload(socket_handle fd, int status, const char *content_type,
                         const char *body, size_t len)
{
    char header[512];
    int header_len;

    header_len = snprintf(header, sizeof(header),
                          "HTTP/1.1 %d %s\r\n"
                          "Content-Type: %s\r\n"
                          "Content-Length: %lu\r\n"
                          "Access-Control-Allow-Origin: *\r\n"
                          "Access-Control-Allow-Methods: GET,POST,DELETE,OPTIONS\r\n"
                          "Access-Control-Allow-Headers: Content-Type\r\n"
                          "Cache-Control: no-store\r\n"
                          "Connection: close\r\n\r\n",
                          status, status_text(status), content_type, (unsigned long)len);
    if (header_len > 0) {
        send_all(fd, header, (size_t)header_len);
    }
    if (len > 0) {
        send_all(fd, body, len);
    }
}

static void send_json(socket_handle fd, int status, const JsonBuf *buf)
{
    send_payload(fd, status, "application/json; charset=utf-8", json_data(buf), buf->len);
}

static const char *mime_type(const char *path)
{
    const char *dot = strrchr(path, '.');

    if (dot == NULL) {
        return "application/octet-stream";
    }
    if (strcmp(dot, ".html") == 0) {
        return "text/html; charset=utf-8";
    }
    if (strcmp(dot, ".js") == 0) {
        return "text/javascript; charset=utf-8";
    }
    if (strcmp(dot, ".css") == 0) {
        return "text/css; charset=utf-8";
    }
    if (strcmp(dot, ".json") == 0) {
        return "application/json; charset=utf-8";
    }
    if (strcmp(dot, ".svg") == 0) {
        return "image/svg+xml";
    }
    if (strcmp(dot, ".png") == 0) {
        return "image/png";
    }
    if (strcmp(dot, ".jpg") == 0 || strcmp(dot, ".jpeg") == 0) {
        return "image/jpeg";
    }
    if (strcmp(dot, ".ico") == 0) {
        return "image/x-icon";
    }
    if (strcmp(dot, ".woff2") == 0) {
        return "font/woff2";
    }
    if (strcmp(dot, ".map") == 0) {
        return "application/json; charset=utf-8";
    }
    return "application/octet-stream";
}

static int read_file(const char *path, char **out_data, size_t *out_len)
{
    FILE *file;
    long size;
    char *data;

    file = fopen(path, "rb");
    if (file == NULL) {
        return 0;
    }
    if (fseek(file, 0, SEEK_END) != 0) {
        fclose(file);
        return 0;
    }
    size = ftell(file);
    if (size < 0) {
        fclose(file);
        return 0;
    }
    rewind(file);

    data = (char *)malloc((size_t)size + 1);
    if (data == NULL) {
        fclose(file);
        return 0;
    }
    if (size > 0 && fread(data, 1, (size_t)size, file) != (size_t)size) {
        free(data);
        fclose(file);
        return 0;
    }
    data[size] = '\0';
    fclose(file);

    *out_data = data;
    *out_len = (size_t)size;
    return 1;
}

static void serve_static(Server *sv, socket_handle fd, const char *path)
{
    char full[1024];
    char *data = NULL;
    size_t len = 0;
    const char *relative = path;

    if (sv->dist_dir[0] == '\0') {
        send_payload(fd, 404, "application/json; charset=utf-8",
                     "{\"error\":{\"code\":-4,\"message\":\"前端产物未部署\"}}", 45);
        return;
    }

    if (strstr(path, "..") != NULL) {
        send_payload(fd, 400, "text/plain; charset=utf-8", "bad path", 8);
        return;
    }
    if (relative[0] == '/') {
        relative++;
    }
    if (relative[0] == '\0') {
        relative = "index.html";
    }

    snprintf(full, sizeof(full), "%s/%s", sv->dist_dir, relative);
    if (!read_file(full, &data, &len)) {
        if (strchr(relative, '.') == NULL) {
            snprintf(full, sizeof(full), "%s/index.html", sv->dist_dir);
            if (read_file(full, &data, &len)) {
                send_payload(fd, 200, "text/html; charset=utf-8", data, len);
                free(data);
                return;
            }
        }
        send_payload(fd, 404, "application/json; charset=utf-8",
                     "{\"error\":{\"code\":-4,\"message\":\"资源不存在\"}}", 44);
        return;
    }

    send_payload(fd, 200, mime_type(full), data, len);
    free(data);
}

/* ---------- 路由分发 ---------- */

static int path_starts(const char *path, const char *prefix)
{
    size_t len = strlen(prefix);

    return strncmp(path, prefix, len) == 0;
}

static void dispatch_api(Server *sv, const Request *req, socket_handle fd)
{
    JsonBuf buf;
    const char *path = req->path;

    json_init(&buf);

    if (strcmp(path, "/api/health") == 0) {
        json_raw(&buf, "{\"status\":\"ok\",\"dataset\":");
        json_string(&buf, sv->dataset);
        json_raw(&buf, ",\"count\":");
        json_int(&buf, sv->count);
        json_raw(&buf, "}");
        send_json(fd, 200, &buf);
    } else if (strcmp(path, "/api/meta") == 0) {
        handle_meta(sv, &buf);
        send_json(fd, 200, &buf);
    } else if (strcmp(path, "/api/datasets") == 0) {
        handle_datasets(sv, &buf);
        send_json(fd, 200, &buf);
    } else if (strcmp(path, "/api/datasets/activate") == 0) {
        if (strcmp(req->method, "POST") != 0) {
            json_error(&buf, (int)DS_ERR_INVALID_ARG, "请使用 POST");
            send_json(fd, 405, &buf);
        } else {
            handle_datasets_activate(sv, req, &buf);
            send_json(fd, 200, &buf);
        }
    } else if (strcmp(path, "/api/songs") == 0) {
        handle_songs(sv, req, &buf);
        send_json(fd, 200, &buf);
    } else if (path_starts(path, "/api/songs/")) {
        handle_song_by_id(sv, path + strlen("/api/songs/"), &buf);
        send_json(fd, 200, &buf);
    } else if (path_starts(path, "/api/hash/probe/")) {
        if (strcmp(req->method, "DELETE") == 0) {
            handle_hash_probe(sv, path + strlen("/api/hash/probe/"), &buf);
        } else {
            json_error(&buf, (int)DS_ERR_INVALID_ARG, "探针只支持 DELETE");
        }
        send_json(fd, 200, &buf);
    } else if (strcmp(path, "/api/avl/find") == 0) {
        handle_avl_find(sv, req, &buf);
        send_json(fd, 200, &buf);
    } else if (strcmp(path, "/api/range") == 0) {
        handle_range(sv, req, &buf);
        send_json(fd, 200, &buf);
    } else if (strcmp(path, "/api/prefix") == 0) {
        handle_prefix(sv, req, &buf);
        send_json(fd, 200, &buf);
    } else if (strcmp(path, "/api/topn") == 0) {
        handle_topn(sv, req, &buf);
        send_json(fd, 200, &buf);
    } else if (strcmp(path, "/api/playlist") == 0) {
        if (strcmp(req->method, "POST") == 0) {
            handle_playlist_post(sv, req, &buf);
        } else if (strcmp(req->method, "DELETE") == 0) {
            handle_playlist_delete(sv, NULL, &buf);
        } else {
            handle_playlist_get(sv, &buf);
        }
        send_json(fd, 200, &buf);
    } else if (path_starts(path, "/api/playlist/")) {
        if (strcmp(req->method, "DELETE") == 0) {
            handle_playlist_delete(sv, path + strlen("/api/playlist/"), &buf);
        } else {
            json_error(&buf, (int)DS_ERR_INVALID_ARG, "只支持 DELETE");
        }
        send_json(fd, 200, &buf);
    } else if (strcmp(path, "/api/history") == 0) {
        if (strcmp(req->method, "POST") == 0) {
            handle_history_post(sv, req, &buf);
        } else if (strcmp(req->method, "DELETE") == 0) {
            handle_history_pop(sv, &buf);
        } else {
            handle_history_get(sv, 1, &buf);
        }
        send_json(fd, 200, &buf);
    } else if (strcmp(path, "/api/history/current") == 0) {
        Song *current = history_peek(sv->history);

        if (current == NULL) {
            json_error(&buf, (int)DS_ERR_EMPTY, "播放历史为空");
        } else {
            json_raw(&buf, "{\"current\":");
            json_song(&buf, current);
            json_raw(&buf, ",\"count\":");
            json_int(&buf, history_size(sv->history));
            json_raw(&buf, "}");
        }
        send_json(fd, 200, &buf);
    } else if (strcmp(path, "/api/perf") == 0) {
        handle_perf(sv, req, &buf);
        send_json(fd, 200, &buf);
    } else if (strcmp(path, "/api/perf/live") == 0) {
        handle_perf_live(sv, &buf);
        send_json(fd, 200, &buf);
    } else if (strcmp(path, "/api/bench") == 0) {
        handle_bench(sv, req, &buf);
        send_json(fd, 200, &buf);
    } else if (strcmp(path, "/api/music/resolve") == 0) {
        handle_music_resolve(req, &buf);
        send_json(fd, 200, &buf);
    } else if (strcmp(path, "/api/music/cover") == 0) {
        handle_music_cover(req, &buf);
        send_json(fd, 200, &buf);
    } else if (strcmp(path, "/api/music/lyric") == 0) {
        handle_music_lyric(req, &buf);
        send_json(fd, 200, &buf);
    } else if (strcmp(path, "/api/openapi") == 0) {
        handle_openapi(&buf);
        send_json(fd, 200, &buf);
    } else {
        json_error(&buf, (int)DS_ERR_NOT_FOUND, "接口不存在");
        send_json(fd, 404, &buf);
    }

    json_free(&buf);
}

static int parse_request(const char *raw, size_t raw_len, Request *req, size_t *body_offset)
{
    const char *line_end;
    const char *space1;
    const char *space2;
    const char *target;
    size_t target_len;
    const char *query;
    size_t path_len;

    line_end = strstr(raw, "\r\n");
    if (line_end == NULL) {
        return 0;
    }

    space1 = memchr(raw, ' ', (size_t)(line_end - raw));
    if (space1 == NULL) {
        return 0;
    }
    space2 = memchr(space1 + 1, ' ', (size_t)(line_end - space1 - 1));
    if (space2 == NULL) {
        return 0;
    }

    path_len = (size_t)(space1 - raw);
    if (path_len >= sizeof(req->method)) {
        path_len = sizeof(req->method) - 1;
    }
    memcpy(req->method, raw, path_len);
    req->method[path_len] = '\0';

    target = space1 + 1;
    target_len = (size_t)(space2 - target);
    query = memchr(target, '?', target_len);
    if (query != NULL) {
        size_t qlen = target_len - (size_t)(query - target) - 1;

        if (qlen >= sizeof(req->query)) {
            qlen = sizeof(req->query) - 1;
        }
        memcpy(req->query, query + 1, qlen);
        req->query[qlen] = '\0';
        target_len = (size_t)(query - target);
    } else {
        req->query[0] = '\0';
    }

    if (target_len >= sizeof(req->path)) {
        target_len = sizeof(req->path) - 1;
    }
    memcpy(req->path, target, target_len);
    req->path[target_len] = '\0';

    *body_offset = (size_t)(strstr(raw, "\r\n\r\n") - raw) + 4;
    (void)raw_len;
    return 1;
}

static void handle_client(Server *sv, socket_handle fd)
{
    static char raw[HEADER_MAX + BODY_MAX];
    Request req;
    size_t used = 0;
    size_t header_end;
    long content_length = 0;
    const char *content_header;

    memset(&req, 0, sizeof(req));

    for (;;) {
        int chunk;

        if (used >= sizeof(raw) - 1) {
            break;
        }
        chunk = recv(fd, raw + used, (int)(sizeof(raw) - 1 - used), 0);
        if (chunk <= 0) {
            return;
        }
        used += (size_t)chunk;
        raw[used] = '\0';
        if (strstr(raw, "\r\n\r\n") != NULL) {
            break;
        }
    }
    raw[used] = '\0';

    {
        size_t body_offset = 0;

        if (!parse_request(raw, used, &req, &body_offset)) {
            send_payload(fd, 400, "application/json; charset=utf-8",
                         "{\"error\":{\"code\":-2,\"message\":\"请求格式非法\"}}", 46);
            return;
        }

        content_header = strstr(raw, "Content-Length:");
        if (content_header == NULL) {
            content_header = strstr(raw, "content-length:");
        }
        if (content_header != NULL) {
            content_length = strtol(content_header + 15, NULL, 10);
        }
        if (content_length < 0) {
            content_length = 0;
        }
        if (content_length > BODY_MAX) {
            content_length = BODY_MAX;
        }
        header_end = body_offset;
        req.body_len = (size_t)content_length;

        if (req.body_len > 0) {
            size_t available = used - header_end;

            if (available < req.body_len) {
                int chunk = recv(fd, raw + used, (int)(req.body_len - available), 0);

                if (chunk > 0) {
                    used += (size_t)chunk;
                    available = used - header_end;
                }
            }
            if (available < req.body_len) {
                req.body_len = available;
            }
            raw[header_end + req.body_len] = '\0';
            req.body = raw + header_end;
        }
    }

    if (strcmp(req.method, "OPTIONS") == 0) {
        send_payload(fd, 204, "text/plain; charset=utf-8", "", 0);
        return;
    }

    if (path_starts(req.path, "/api/")) {
        dispatch_api(sv, &req, fd);
        return;
    }

    if (strcmp(req.method, "GET") != 0 && strcmp(req.method, "HEAD") != 0) {
        send_payload(fd, 405, "application/json; charset=utf-8",
                     "{\"error\":{\"code\":-2,\"message\":\"方法不支持\"}}", 44);
        return;
    }

    serve_static(sv, fd, req.path);
}

/* ---------- 启动与主循环 ---------- */

static const char *pick_dir(const char *const *candidates, int count, char *buffer,
                           size_t size, const char *probe)
{
    int i;

    for (i = 0; i < count; i++) {
        char path[1024];

        snprintf(path, sizeof(path), "%s/%s", candidates[i], probe);
        if (file_exists(path)) {
            copy_text(buffer, size, candidates[i]);
            return buffer;
        }
    }
    copy_text(buffer, size, candidates[0]);
    return buffer;
}

int server_run(const ServerConfig *config)
{
    static const char *const data_candidates[] = {"data", "../data", "../../data"};
    static const char *const dist_candidates[] = {"web/dist", "../web/dist", "../../web/dist"};
    static const char *const results_candidates[] = {"results", "../results", "../../results"};
    Server sv;
    socket_handle listener;
    struct sockaddr_in address;
    int reuse = 1;
    int port;
    char dataset[256];

#ifdef _WIN32
    WSADATA wsa;

    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        printf("WSAStartup 失败\n");
        return 1;
    }
    SetConsoleOutputCP(65001);
#endif

    memset(&sv, 0, sizeof(sv));
    if (config != NULL && config->data_dir != NULL) {
        copy_text(sv.data_dir, sizeof(sv.data_dir), config->data_dir);
    } else {
        pick_dir(data_candidates, 3, sv.data_dir, sizeof(sv.data_dir), "sample_songs.csv");
    }
    if (config != NULL && config->dist_dir != NULL) {
        copy_text(sv.dist_dir, sizeof(sv.dist_dir), config->dist_dir);
    } else {
        pick_dir(dist_candidates, 3, sv.dist_dir, sizeof(sv.dist_dir), "index.html");
    }
    if (config != NULL && config->results_dir != NULL) {
        copy_text(sv.results_dir, sizeof(sv.results_dir), config->results_dir);
    } else {
        pick_dir(results_candidates, 3, sv.results_dir, sizeof(sv.results_dir),
                 "perf_10k.csv");
    }
    copy_text(dataset, sizeof(dataset),
              (config != NULL && config->dataset != NULL) ? config->dataset
                                                          : "songs_163music.csv");
    port = (config != NULL && config->port > 0) ? config->port : 8080;

    sv.started_ms = now_ms();
    if (!server_load_dataset(&sv, dataset)) {
        printf("数据加载失败：%s/%s\n", sv.data_dir, dataset);
        return 1;
    }

    printf("数据集：%s（%d 首，加载 %.1f ms）\n", sv.dataset, sv.count, sv.load_ms);
    printf("索引：哈希 %d、日期树 %d、时长树 %d、歌名 Trie %d 节点、歌手 Trie %d 节点\n",
           hash_size(sv.hash), avl_size(sv.date_tree), avl_size(sv.dur_tree),
           trie_node_count(sv.title_trie), trie_node_count(sv.artist_trie));

    listener = socket(AF_INET, SOCK_STREAM, 0);
    if (listener == INVALID_SOCKET_HANDLE) {
        printf("创建监听套接字失败\n");
        return 1;
    }
    setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, (const char *)&reuse, sizeof(reuse));

    memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_ANY);
    address.sin_port = htons((unsigned short)port);

    if (bind(listener, (struct sockaddr *)&address, sizeof(address)) != 0) {
        printf("端口 %d 绑定失败，可能已被占用\n", port);
        closesocket(listener);
        return 1;
    }
    if (listen(listener, 64) != 0) {
        printf("监听失败\n");
        closesocket(listener);
        return 1;
    }

    {
        char index_probe[1024];

        snprintf(index_probe, sizeof(index_probe), "%s/index.html", sv.dist_dir);
        printf("前端目录：%s%s\n", sv.dist_dir,
               file_exists(index_probe) ? "" : "（未找到构建产物，仅提供 API）");
    }
    printf("服务已启动：http://127.0.0.1:%d\n", port);
    fflush(stdout);

    for (;;) {
        struct sockaddr_in peer;
        int peer_len = (int)sizeof(peer);
        socket_handle client = accept(listener, (struct sockaddr *)&peer, &peer_len);

        if (client == INVALID_SOCKET_HANDLE) {
            continue;
        }
        handle_client(&sv, client);
        closesocket(client);
    }

    return 0;
}
