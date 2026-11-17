#include "ltx_app.h"
#include "ltx.h"

// 系统 APP 链表头
struct ltx_App_stu ltx_sys_app_list = {.next = NULL,};

// 应用程序 API
int ltx_App_init(struct ltx_App_stu *app){
    if(app == NULL){
        return -1;
    }

    if(app->name == NULL){
        return -2;
    }

    if(app->init == NULL || app->pause == NULL || app->resume == NULL || app->destroy == NULL){
        return -3;
    }

    // 执行用户自定义内容
    if(app->init(app)){
        return -9;
    }

    // 添加到管理链表
    if(app->next != NULL){ // 已经在列表中
        goto ltx_App_init_over;
    }

    // O(n)
    struct ltx_App_stu **pApp = &(ltx_sys_app_list.next);
    while((*pApp) != NULL){
        pApp = &((*pApp)->next);
    }
    *pApp = app;
    app->next = NULL;

ltx_App_init_over:
    // 初始化完成
    app->status = ltx_App_status_pause;
    app->is_initialized = 1;

    return 0;
}

int ltx_App_pause(struct ltx_App_stu *app){
    if(!app->is_initialized){
        return -1;
    }

    // 执行用户自定义内容
    app->pause(app);
    app->status = ltx_App_status_pause;

    return 0;
}

int ltx_App_resume(struct ltx_App_stu *app){
    if(!app->is_initialized){
        return -1;
    }

    // 执行用户自定义内容
    app->resume(app);
    app->status = ltx_App_status_running;

    return 0;
}

int ltx_App_destroy(struct ltx_App_stu *app){
    if(!app->is_initialized){
        return 0;
    }
    
    struct ltx_App_stu *pApp = ltx_sys_app_list.next;

    if(pApp == NULL){
        goto ltx_App_destroy_over;
    }
    if(pApp == app){
        ltx_sys_app_list.next = app->next;
        app->next = NULL;

        goto ltx_App_destroy_over;
    }
    while(pApp->next != app && pApp->next != NULL){
        pApp = pApp->next;
    }

    if(pApp->next == app){
        pApp->next = app->next;
        app->next = NULL;
    }
    
ltx_App_destroy_over:
    app->is_initialized = 0;
    app->status = ltx_App_status_pause;

    // 执行用户自定义内容
    app->destroy(app);

    return 0;
}
