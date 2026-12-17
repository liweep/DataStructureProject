/*
 * 文件：server_main.c
 * 模块：第 2 期 Web 服务层——命令行入口
 * 说明：ds_server [--port 8080] [--data 目录] [--dist 目录] [--results 目录] [--dataset 文件]
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "server.h"

static void print_usage(void)
{
    printf("用法：ds_server [选项]\n");
    printf("  --port <端口>       监听端口，默认 8080\n");
    printf("  --data <目录>       CSV 数据目录，默认自动探测 data/\n");
    printf("  --dist <目录>       前端构建产物目录，默认自动探测 web/dist/\n");
    printf("  --results <目录>    性能 CSV 目录，默认自动探测 results/\n");
    printf("  --dataset <文件名>  启动加载的数据集，默认 songs_163music.csv\n");
}

int main(int argc, char **argv)
{
    ServerConfig config;
    int i;

    config.port = 8080;
    config.data_dir = NULL;
    config.dist_dir = NULL;
    config.results_dir = NULL;
    config.dataset = NULL;

    for (i = 1; i < argc; i++) {
        const char *arg = argv[i];
        const char *value = (i + 1 < argc) ? argv[i + 1] : NULL;

        if (strcmp(arg, "--help") == 0 || strcmp(arg, "-h") == 0) {
            print_usage();
            return 0;
        }
        if (value == NULL) {
            printf("选项 %s 缺少参数\n", arg);
            print_usage();
            return 1;
        }

        if (strcmp(arg, "--port") == 0) {
            config.port = atoi(value);
            if (config.port <= 0 || config.port > 65535) {
                printf("端口非法：%s\n", value);
                return 1;
            }
        } else if (strcmp(arg, "--data") == 0) {
            config.data_dir = value;
        } else if (strcmp(arg, "--dist") == 0) {
            config.dist_dir = value;
        } else if (strcmp(arg, "--results") == 0) {
            config.results_dir = value;
        } else if (strcmp(arg, "--dataset") == 0) {
            config.dataset = value;
        } else {
            printf("未知选项：%s\n", arg);
            print_usage();
            return 1;
        }
        i++;
    }

    return server_run(&config);
}
