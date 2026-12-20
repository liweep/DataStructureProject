/*
 * 文件：server.h
 * 模块：第 2 期 Web 服务层——启动与配置
 * 说明：把六个模块的公开接口包装为 REST，并托管前端构建产物。
 */
#ifndef DS_SERVER_H
#define DS_SERVER_H

typedef struct {
    const char *data_dir;   /* CSV 所在目录，用于列举与切换数据集 */
    const char *dist_dir;   /* 前端构建产物目录，缺失时只提供 API */
    const char *dataset;    /* 启动时加载的 CSV 文件名 */
    const char *results_dir;/* 性能实证 CSV 目录 */
    int port;
} ServerConfig;

/* 返回 0 表示正常退出，非 0 表示初始化失败。 */
int server_run(const ServerConfig *config);

#endif /* DS_SERVER_H */
