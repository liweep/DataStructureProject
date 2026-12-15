/*
 * 文件：app.h
 * 模块：命令行菜单与系统集成（M1）
 * 标注：【AI 可辅助】Day 1 接口草案，本人复核后作为第 2 天接口基线
 * 说明：app_run 负责加载数据、菜单循环与错误码统一提示。
 */
#ifndef DS_APP_H
#define DS_APP_H

/* 返回 0 表示正常结束，非 0 表示初始化失败或致命错误。 */
int app_run(void);

#endif /* DS_APP_H */
