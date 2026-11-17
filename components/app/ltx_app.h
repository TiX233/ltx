/**
 * @file ltx_app.h
 * @author realTiX
 * @brief 基于 ltx.h 的简易应用程序框架。
 * @version 4.1
 * @date 2025-10-09 (0.1, 初步完成)
 *       2025-11-16 (0.2, 更正部分注释)
 *       2025-11-17 (0.3, 为任务与应用添加列表与名字，便于管理；添加任务设置名称 api；部分 api 有变动)
 *       2025-11-19 (0.4, 增加添加 app 时检查是否已添加过)
 *       2025-11-19 (0.5, 将命名从 rtx 改为 ltx，避免重名)
 *       2025-12-01 (0.6, 更正部分注释)
 *       2025-12-03 (0.7, 补充初始化错误返回)
 * 
 *       2026-01-12 (2.0, 重构，适配 ltx V2)
 *       2026-01-20 (2.1, 修复无法将 task 添加进 app 的 bug)
 * 
 *       2026-01-28 (3.0, 重构，适配 ltx V3，V3 删除了定时器，所以周期任务使用闹钟代替定时器)
 * 
 *       2026-11-04 (4.0b, 删除 task；app 暂时不支持多核下使用)
 *       2026-11-05 (4.1, 增加便于创建 app 程序结构的宏)
 * 
 * @copyright Copyright (c) 2025-2026, realTiX
 * @license Apache-2.0
 * 
 * SPDX-FileCopyrightText: 2025-2026 realTiX
 * SPDX-License-Identifier: Apache-2.0
 * 
 */
#ifndef __LTX_APP_H__
#define __LTX_APP_H__

#include "ltx.h"

#define _LTX_CAT(a, b) a##b
#define LTX_CAT(a, b) _LTX_CAT(a, b)

#define _LTX_TO_STR(x) #x
#define LTX_TO_STR(x)  _LTX_TO_STR(x)

#if 0
#define _ltx_app_cb_init  LTX_CAT(app_init_, app_name)
#define _ltx_app_cb_pause  LTX_CAT(app_pause_, app_name)
#define _ltx_app_cb_resume  LTX_CAT(app_resume_, app_name)
#define _ltx_app_cb_destroy  LTX_CAT(app_destroy_, app_name)

#define _ltx_app_obj()  int LTX_CAT(app_init_, app_name)(struct ltx_App_stu *app); \
                        int LTX_CAT(app_pause_, app_name)(struct ltx_App_stu *app); \
                        int LTX_CAT(app_resume_, app_name)(struct ltx_App_stu *app); \
                        int LTX_CAT(app_destroy_, app_name)(struct ltx_App_stu *app); \
                        struct ltx_App_stu app_name = { \
                                            .is_initialized = 0, \
                                            .status = ltx_App_status_pause, \
                                            .name = LTX_TO_STR(app_name), \
                                            .init = _ltx_app_cb_init, \
                                            .pause = _ltx_app_cb_pause, \
                                            .resume = _ltx_app_cb_resume, \
                                            .destroy = _ltx_app_cb_destroy, \
                                            .next = NULL, \
                                        }
#else 
#define _ltx_app_obj(app_name)  static int _ltx_app_cb_init(struct ltx_App_stu *app); \
                                static int _ltx_app_cb_pause(struct ltx_App_stu *app); \
                                static int _ltx_app_cb_resume(struct ltx_App_stu *app); \
                                static int _ltx_app_cb_destroy(struct ltx_App_stu *app); \
                                struct ltx_App_stu app_name = { \
                                            .is_initialized = 0, \
                                            .status = ltx_App_status_pause, \
                                            .name = LTX_TO_STR(app_name), \
                                            .init = _ltx_app_cb_init, \
                                            .pause = _ltx_app_cb_pause, \
                                            .resume = _ltx_app_cb_resume, \
                                            .destroy = _ltx_app_cb_destroy, \
                                            .next = NULL, \
                                        }
#endif


// 程序运行状态枚举
typedef enum {
    ltx_App_status_pause = 0,
    ltx_App_status_running = 1,
} ltx_App_status_e;

// 应用程序结构体
struct ltx_App_stu {
    uint8_t is_initialized;
    uint8_t status;
    const char *name;

    int (*init)(struct ltx_App_stu *app);
    int (*pause)(struct ltx_App_stu *app);
    int (*resume)(struct ltx_App_stu *app);
    int (*destroy)(struct ltx_App_stu *app);
    
    struct ltx_App_stu *next; // 初始不为 NULL 的话则该 app 无法添加进列表
};

// 应用列表
extern struct ltx_App_stu ltx_sys_app_list;

// 应用程序 API
int ltx_App_init(struct ltx_App_stu *app);
int ltx_App_pause(struct ltx_App_stu *app);
int ltx_App_resume(struct ltx_App_stu *app);
int ltx_App_destroy(struct ltx_App_stu *app);

#endif // __LTX_APP_H__
