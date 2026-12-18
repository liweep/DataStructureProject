// 支撑 (1)~(7)：CSV 数据加载与 Song 存储
// 【本人自研实现，禁止调包】负责人：利亿林　学号：036254137

#include "song.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CSV_HEADER "id,title,artist,release_date,duration_sec"

#define CSV_LINE_MAX 1024

#define SONG_DURATION_MIN 1
#define SONG_DURATION_MAX 36000

void song_store_free(Song *songs)
{
    free(songs);
}

static void strip_line_end(char *line)
{
    size_t len = strlen(line);

    while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r')) {
        len--;
        line[len] = '\0';
    }
}

static int is_blank_line(const char *line)
{
    const char *p = line;

    while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') {
        p++;
    }
    return *p == '\0';
}

static int parse_long_field(const char *text, long *out_value)
{
    char *end_ptr = NULL;
    long value;

    if (text == NULL || *text == '\0') {
        return 0;
    }

    value = strtol(text, &end_ptr, 10);
    if (end_ptr == text || *end_ptr != '\0') {
        return 0;
    }

    *out_value = value;
    return 1;
}

static int is_leap_year(int year)
{
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

static int days_in_month(int year, int month)
{
    static const int table[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

    if (month == 2 && is_leap_year(year)) {
        return 29;
    }
    return table[month - 1];
}

static int parse_release_date(const char *text, int *out_date)
{
    int year;
    int month;
    int day;
    int i;

    if (text == NULL || strlen(text) != 8) {
        return 0;
    }
    for (i = 0; i < 8; i++) {
        if (text[i] < '0' || text[i] > '9') {
            return 0;
        }
    }

    year = (text[0] - '0') * 1000 + (text[1] - '0') * 100 + (text[2] - '0') * 10
           + (text[3] - '0');
    month = (text[4] - '0') * 10 + (text[5] - '0');
    day = (text[6] - '0') * 10 + (text[7] - '0');

    if (year < 1900 || year > 2100) {
        return 0;
    }
    if (month < 1 || month > 12) {
        return 0;
    }
    if (day < 1 || day > days_in_month(year, month)) {
        return 0;
    }

    *out_date = year * 10000 + month * 100 + day;
    return 1;
}

static int split_fields(char *line, char *fields[5])
{
    int comma_count = 0;
    char *p = line;

    fields[0] = line;
    while (*p != '\0') {
        if (*p == ',') {
            if (comma_count >= 4) {
                return 0;
            }
            *p = '\0';
            comma_count++;
            fields[comma_count] = p + 1;
        }
        p++;
    }

    return comma_count == 4;
}

static DsStatus fill_song_from_line(Song *song, char *line)
{
    char *fields[5];
    long id_value;
    long duration_value;
    int release_date;

    strip_line_end(line);
    if (!split_fields(line, fields)) {
        return DS_ERR_PARSE;
    }

    if (!parse_long_field(fields[0], &id_value) || id_value <= 0 || id_value > 2147483647L) {
        return DS_ERR_PARSE;
    }

    if (fields[1][0] == '\0' || strlen(fields[1]) >= SONG_TITLE_MAX) {
        return DS_ERR_PARSE;
    }
    if (fields[2][0] == '\0' || strlen(fields[2]) >= SONG_ARTIST_MAX) {
        return DS_ERR_PARSE;
    }

    if (!parse_release_date(fields[3], &release_date)) {
        return DS_ERR_PARSE;
    }

    if (!parse_long_field(fields[4], &duration_value)) {
        return DS_ERR_PARSE;
    }
    if (duration_value < SONG_DURATION_MIN || duration_value > SONG_DURATION_MAX) {
        return DS_ERR_INVALID_DURATION;
    }

    memset(song, 0, sizeof(*song));
    song->id = (int)id_value;
    memcpy(song->title, fields[1], strlen(fields[1]) + 1);
    memcpy(song->artist, fields[2], strlen(fields[2]) + 1);
    song->release_date = release_date;
    song->duration_sec = (int)duration_value;
    return DS_OK;
}

DsStatus song_store_load_csv(const char *path, Song **out_songs, int *out_count)
{
    FILE *file;
    char line[CSV_LINE_MAX];
    Song *songs;
    int data_lines = 0;
    int loaded = 0;

    if (path == NULL || out_songs == NULL || out_count == NULL) {
        return DS_ERR_NULL;
    }

    *out_songs = NULL;
    *out_count = 0;

    file = fopen(path, "r");
    if (file == NULL) {
        return DS_ERR_IO;
    }

    if (fgets(line, sizeof(line), file) == NULL) {
        fclose(file);
        return DS_ERR_PARSE;
    }
    strip_line_end(line);
    if (strcmp(line, CSV_HEADER) != 0) {
        fclose(file);
        return DS_ERR_PARSE;
    }

    while (fgets(line, sizeof(line), file) != NULL) {
        if (is_blank_line(line)) {
            continue;
        }
        data_lines++;
    }

    if (data_lines == 0) {
        fclose(file);
        return DS_OK;
    }

    songs = (Song *)malloc((size_t)data_lines * sizeof(Song));
    if (songs == NULL) {
        fclose(file);
        return DS_ERR_MEMORY;
    }

    rewind(file);
    if (fgets(line, sizeof(line), file) == NULL) {
        free(songs);
        fclose(file);
        return DS_ERR_PARSE;
    }

    while (loaded < data_lines && fgets(line, sizeof(line), file) != NULL) {
        DsStatus status;

        if (is_blank_line(line)) {
            continue;
        }

        status = fill_song_from_line(&songs[loaded], line);
        if (status != DS_OK) {
            free(songs);
            fclose(file);
            return status;
        }
        loaded++;
    }

    if (loaded != data_lines) {
        free(songs);
        fclose(file);
        return DS_ERR_PARSE;
    }

    fclose(file);
    *out_songs = songs;
    *out_count = data_lines;
    return DS_OK;
}
