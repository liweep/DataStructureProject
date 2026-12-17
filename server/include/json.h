/*
 * 文件：json.h
 * 模块：第 2 期 Web 服务层——极简 JSON 缓冲与请求体取值
 * 说明：只依赖 C11 标准库；所有函数在内存不足时置 failed 标记，不再继续扩容。
 */
#ifndef DS_JSON_H
#define DS_JSON_H

#include <stddef.h>

typedef struct {
    char *data;
    size_t len;
    size_t cap;
    int failed;
} JsonBuf;

void json_init(JsonBuf *buf);
void json_free(JsonBuf *buf);
void json_reset(JsonBuf *buf);

void json_raw(JsonBuf *buf, const char *text);
void json_string(JsonBuf *buf, const char *text);
void json_int(JsonBuf *buf, long long value);
void json_double(JsonBuf *buf, double value, int decimals);
void json_bool(JsonBuf *buf, int value);
void json_key(JsonBuf *buf, const char *key);

const char *json_data(const JsonBuf *buf);

/* 从扁平的 JSON 对象请求体中取字段，成功返回 1。 */
int json_body_int(const char *body, const char *key, long *out_value);
int json_body_string(const char *body, const char *key, char *out_text, size_t out_size);

#endif /* DS_JSON_H */
