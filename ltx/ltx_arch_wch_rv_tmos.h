/**
 * 本配置适用于沁恒 tmos 环境下，将 ltx 跑在 tmos 的一个任务内。
 * 一定要将 ltx_config.h 内的 ltx_cfg_USE_IDLE_SLEEP 宏打开，否则不会出让调度权给外部 tmos
 * 任务样例：
    tmosTaskID __ltx_tmos_task_id;
    tmosEvents __ltx_tmos_task(tmosTaskID taskID, tmosEvents event){
        
        ltx_Sys_scheduler(0);

        return 0;
    }

    __HIGH_CODE
    __attribute__((noinline))
    void Main_Circulation()
    {
        // 必须先分配 tmos 任务获取到 task_id 才能使用 ltx 功能，比如发布事件、创建 app 等等
        // 为 ltx 分配 tmos 任务
        __ltx_tmos_task_id = TMOS_ProcessEventRegister(__ltx_tmos_task);

        // 创建 app 并运行
        ltx_App_init(&app_xxx);
        ltx_App_resume(&app_xxx);

        while(1)
        {
            TMOS_SystemProcess();
        }
    }
 */

#ifndef __LTX_ARCH_WCH_RV_TMOS_H__
#define __LTX_ARCH_WCH_RV_TMOS_H__

#include "ltx_config.h"
// 这里需要改成所使用芯片的 sdk 的对应头文件，比如 ch57x ch58x 之类的
#include "CH59x_common.h"
#include "core_riscv.h"
#include "CH59xBLE_LIB.h"

// 有时候，内存不同步可能会导致一些系统配置不起作用，从而出现一些奇奇怪怪的现象
// 您可以考虑合理插入 DMB/DSB/ISB 等等指令来冲刷流水线

// 进出临界区宏
#if (ltx_cfg_CORE_NUM == 1)
    // 单核只用关中断
    #define _LTX_CRITICAL_INTO()                do{PFIC_DisableAllIRQ();}while(0)
    #define _LTX_CRITICAL_OUTO()                do{PFIC_EnableAllIRQ();}while(0)
#else
    // 沁恒应该是没有多核同构的芯片，这里先不写
    #error "TODO"
    #define ltx_cfg_USE_SPIN_LOCK
    typedef volatile uint32_t spin_type_t;
    extern spin_type_t __g_spin_lock;
    // 多核则先关中断再自旋
    // 在单片机上，可以关中断保证核心/线程不被挂起，所以自旋锁会比 cas 高效，因为只有释放锁导致其它核心 cache miss 才会让其它核心产生总线流量
    // 而 pc 上，如果持有自旋锁后线程挂起，那么其它所有等待自旋锁的任务都得停住等它恢复，所以 cas 虽然会频繁访问总线刷新数据，但是不会一损俱损
    #define _LTX_CRITICAL_INTO()                do{ \
                                                    __disable_irq(); /* 防止核心自己的任务与中断死锁 */ \
                                                    while(1){ /* 自旋，防止多核竞争 */ \
                                                        if(__LDREXW(&__g_spin_lock) == 0){ /* 读取并标记独占 */\
                                                            if(__STREXW(1, &__g_spin_lock) == 0){ /* 尝试写入 1 */ \
                                                                break; /* 获取锁成功 */ \
                                                            } \
                                                        } \
                                                    } \
                                                    __DMB(); \
                                                }while(0)

    #define _LTX_CRITICAL_OUTO()                do{ \
                                                    __DMB(); \
                                                    __STREXW(0, &__g_spin_lock); \
                                                    __enable_irq(); \
                                                }while(0)
#endif

// 系统时间戳获取
#define ltx_Sys_get_tick()                      (TickType_t)TMOS_GetSystemClock()

// 空闲休眠相关配置
#ifdef ltx_cfg_USE_IDLE_SLEEP
    // 恢复调度器执行，默认为唤醒 cpu
    // 如果调度器跑在 rtos 的一个线程，那么可以设置为发送信号量
    // 这里配置为发送 tmos 事件
    extern tmosTaskID __ltx_tmos_task_id;
    #define _LTX_SET_SCHEDULE_FLAG()            tmos_set_event(__ltx_tmos_task_id, 0x01)

    // 实际休眠时间可以比 ticks 小，因为醒来后调度器还会判断一次时间戳，然后继续传递新值要求休眠新 ticks
    // 如果实际休眠时间比 ticks 大，调度器也能正确处理需要弹出的 alarm，但是会影响任务实时性
    // 如果调度器是跑在 rtos 的一个线程内，那么可以改成等待信号量，超时时间就用 sleep_ticks，并将 _LTX_SET_SCHEDULE_FLAG(); 设置为发送信号量
    #define ltx_hook_idle_in(core_id, sleep_ticks)  do{ \
                                                        /* printf("---(%d)idle in, slp: %d---(%d)\n", core_id, sleep_ticks, ltx_Sys_get_tick()); */ \
                                                        /* 根据 sleep_ticks 设置硬件定时器中断，比如 lptimer 或者 RTC */ \
                                                        /* 这里设置为配置 tmos 定时器，也就是告知 tmos 在 sleep_ticks 之后唤醒 ltx 所在任务 */ \
                                                        if(sleep_ticks != LTX_INFINITE_TICK){ \
                                                            tmos_start_task(__ltx_tmos_task_id, 0x01, sleep_ticks); \
                                                        } \
                                                        /* 幸福者出让，等待 tmos 唤醒事件 */ \
                                                        return ; \
                                                    }while(0)
#endif

#endif // __LTX_ARCH_WCH_RV_TMOS_H__
