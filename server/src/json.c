/*
 * 文件：json.c
 * 模块：第 2 期 Web 服务层——极简 JSON 缓冲与请求体取值
 * 说明：不引入第三方库，只实现本项目所需的写入与扁平对象取值。
 */

#include "json.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define JSON_INIT_CAPACITY 512

static int json_reserve(JsonBuf *buf, size_t extra)
{
    size_t need;
    size_t cap;
    char *grown;

    if (buf == NULL || buf->failed) {
        return 0;
    }

    need = buf->len + extra + 1;
    if (need <= buf->cap) {
        return 1;
    }

    cap = (buf->cap > 0) ? buf->cap : JSON_INIT_CAPACITY;
    while (cap < need) {
        cap *= 2;
    }

    grown = (char *)realloc(buf->data, cap);
    if (grown == NULL) {
        buf->failed = 1;
        return 0;
    }

    buf->data = grown;
    buf->cap = cap;
    return 1;
}

void json_init(JsonBuf *buf)
{
    if (buf == NULL) {
        return;
    }
    buf->data = NULL;
    buf->len = 0;
    buf->cap = 0;
    buf->failed = 0;
    json_reserve(buf, JSON_INIT_CAPACITY);
    if (buf->data != NULL) {
        buf->data[0] = '\0';
    }
}

void json_free(JsonBuf *buf)
{
    if (buf == NULL) {
        return;
    }
    free(buf->data);
    buf->data = NULL;
    buf->len = 0;
    buf->cap = 0;
    buf->failed = 0;
}

void json_reset(JsonBuf *buf)
{
    if (buf == NULL) {
        return;
    }
    buf->len = 0;
    buf->failed = 0;
    if (buf->data != NULL) {
        buf->data[0] = '\0';
    }
}

void json_raw(JsonBuf *buf, const char *text)
{
    size_t len;

    if (buf == NULL || text == NULL || buf->failed) {
        return;
    }

    len = strlen(text);
    if (!json_reserve(buf, len)) {
        return;
    }
    memcpy(buf->data + buf->len, text, len);
    buf->len += len;
    buf->data[buf->len] = '\0';
}

void json_string(JsonBuf *buf, const char *text)
{
    static const char hex[] = "0123456789abcdef";
    const unsigned char *p;

    if (buf == NULL || buf->failed) {
        return;
    }
    if (text == NULL) {
        json_raw(buf, "null");
        return;
    }

    if (!json_reserve(buf, 2)) {
        return;
    }
    buf->data[buf->len++] = '"';

    for (p = (const unsigned char *)text; *p != '\0'; p++) {
        unsigned char c = *p;

        if (c == '"' || c == '\\') {
            if (!json_reserve(buf, 2)) {
                return;
            }
            buf->data[buf->len++] = '\\';
            buf->data[buf->len++] = (char)c;
        } else if (c == '\n') {
            json_raw(buf, "\\n");
        } else if (c == '\r') {
            json_raw(buf, "\\r");
        } else if (c == '\t') {
            json_raw(buf, "\\t");
        } else if (c < 0x20) {
            char esc[6];

            esc[0] = '\\';
            esc[1] = 'u';
            esc[2] = '0';
            esc[3] = '0';
            esc[4] = hex[(c >> 4) & 0x0F];
            esc[5] = hex[c & 0x0F];
            if (!json_reserve(buf, 6)) {
                return;
            }
            memcpy(buf->data + buf->len, esc, 6);
            buf->len += 6;
        } else {
            if (!json_reserve(buf, 1)) {
                return;
            }
            buf->data[buf->len++] = (char)c;
        }
    }

    if (!json_reserve(buf, 1)) {
        return;
    }
    buf->data[buf->len++] = '"';
    buf->data[buf->len] = '\0';
}

void json_int(JsonBuf *buf, long long value)
{
    char text[32];

    snprintf(text, sizeof(text), "%lld", value);
    json_raw(buf, text);
}

void json_double(JsonBuf *buf, double value, int decimals)
{
    char text[64];

    if (decimals < 0) {
        decimals = 0;
    }
    if (decimals > 6) {
        decimals = 6;
    }
    snprintf(text, sizeof(text), "%.*f", decimals, value);
    json_raw(buf, text);
}

void json_bool(JsonBuf *buf, int value)
{
    json_raw(buf, value ? "true" : "false");
}

void json_key(JsonBuf *buf, const char *key)
{
    json_string(buf, key);
    json_raw(buf, ":");
}

const char *json_data(const JsonBuf *buf)
{
    if (buf == NULL || buf->data == NULL) {
        return "";
    }
    return buf->data;
}

static const char *find_key(const char *body, const char *key)
{
    char pattern[128];
    const char *hit;

    if (body == NULL || key == NULL) {
        return NULL;
    }
    if (strlen(key) + 3 > sizeof(pattern)) {
        return NULL;
    }

    snprintf(pattern, sizeof(pattern), "\"%s\"", key);
    hit = strstr(body, pattern);
    if (hit == NULL) {
        return NULL;
    }

    hit += strlen(pattern);
    while (*hit == ' ' || *hit == '\t' || *hit == '\n' || *hit == '\r') {
        hit++;
    }
    if (*hit != ':') {
        return NULL;
    }
    hit++;
    while (*hit == ' ' || *hit == '\t' || *hit == '\n' || *hit == '\r') {
        hit++;
    }
    return hit;
}

int json_body_int(const char *body, const char *key, long *out_value)
{
    const char *p = find_key(body, key);

    if (p == NULL || out_value == NULL) {
        return 0;
    }
    if (!isdigit((unsigned char)*p) && *p != '-' && *p != '+') {
        return 0;
    }

    *out_value = strtol(p, NULL, 10);
    return 1;
}

int json_body_string(const char *body, const char *key, char *out_text, size_t out_size)
{
    const char *p = find_key(body, key);
    size_t len = 0;

    if (p == NULL || out_text == NULL || out_size == 0 || *p != '"') {
        return 0;
    }
    p++;

    while (*p != '\0' && *p != '"') {
        if (len + 1 >= out_size) {
            return 0;
        }
        if (*p == '\\' && p[1] != '\0') {
            p++;
            switch (*p) {
            case 'n':
                out_text[len++] = '\n';
                break;
            case 'r':
                out_text[len++] = '\r';
                break;
            case 't':
                out_text[len++] = '\t';
                break;
            default:
                out_text[len++] = *p;
                break;
            }
            p++;
            continue;
        }
        out_text[len++] = *p;
        p++;
    }

    if (*p != '"') {
        return 0;
    }
    out_text[len] = '\0';
    return 1;
}
