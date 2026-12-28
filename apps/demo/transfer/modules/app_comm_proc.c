/*********************************************************************************************
    *   Filename        : app_comm_proc.c

    *   Description     :

    *   Author          :

    *   Email           : @zh-jieli.com

    *   Last modifiled  : 2024-03-10 14:01

    *   Copyright:(c)JIELI  2011-2026  @ , All Rights Reserved.
*********************************************************************************************/
#include "includes.h"
#include <stdlib.h>
#include "../examples/trans_data/led_dp_ctrl.h"  // DP引脚LED深睡锁
#include "scale_uart/scale_uart.h"               // 称重串口深睡锁
#include "app_action.h"
#include "app_config.h"
#include "app_comm_bt.h"
#include "app_modules.h"
#include "app_comm_proc.h"
#include "update_loader_download.h"
#include "usb_stack.h"
#include "app_main.h"
#include "msg.h"
#include "cpu_debug.h"
#include "rcsp_bluetooth.h"
#include "btcontroller_config.h"

#define LOG_TAG_CONST       COMM_PROC
#define LOG_TAG             "[COMM_PROC]"
#define LOG_ERROR_ENABLE
#define LOG_DEBUG_ENABLE
#define LOG_INFO_ENABLE
/* #define LOG_DUMP_ENABLE */
#define LOG_CLI_ENABLE
#include "log.h"
/* #include "debug.h" */
static int logout_cnt;
#define LOGOUT_CNT_MAX       (0x100)

LP_RUNCODE_AT(.lp_running.app.text)
int app_comm_process_handler(int *msg)
{
    wdt_clear();//do everytime

    logout_cnt++;
    if (logout_cnt > LOGOUT_CNT_MAX) {
        putchar('~');
        logout_cnt = 0;
    }

#ifdef CONFIG_SDK_DEBUG_LOG
    sdk_cpu_debug_loop_call();
#endif

#if UPDATE_V2_EN && TESTBOX_BT_UPDATE_EN
    testbox_update_msg_handle(msg[0]);
#endif

#if UPDATE_V2_EN && TESTBOX_UART_UPDATE_EN
    uart_update_msg_handle(msg[0]);
#endif

#if TCFG_OTG_USB_DEV_EN && TCFG_PC_ENABLE
    usb_otg_event_handler(msg[0]);
#endif

    if (msg[0] == MSG_TYPE_EVENT) {
        main_sys_event_msg_handle(msg);
    }

#if CONFIG_APP_OTA_EN
    app_update_start(msg[0]);
    if (rcsp_update_is_start()) {
        //donot enter sleep
        return 0;
    }
#endif

    if (TCFG_NORMAL_SET_DUT_MODE
        || BT_MODE_IS(BT_BQB) || BT_MODE_IS(BT_FCC) || BT_MODE_IS(BT_FRE)) {
        //增加 flash 干扰测试
        IcuFlushinvAll();
    }

    if (msg[0] != NO_MSG || msg_lowpower_idle_query() == 0) {
        //conntinue check msg
        return 0;
    }

    /* LED闪烁期间禁止进入深度休眠, 保证闪烁定时器精确 */
    /* 称重串口工作期间也禁止深睡: UART不支持接收唤醒, 深睡会丢失从机数据 */
    if (led_dp_blink_lock || scale_uart_need_awake()) {
        __asm__ volatile("idle");
        return 0;
    }

#if (TCFG_LOWPOWER_LOWPOWER_SEL)
    /* 调试: 进入深睡前翻转LED, 醒后翻转回来, 观察LED是否闪烁判断是否进深睡 */
    
    sys_power_down(4000000);
    
#else
    __asm__ volatile("idle");//避免非低功耗模式下CPU满载运行
#endif

    return 0;
}

