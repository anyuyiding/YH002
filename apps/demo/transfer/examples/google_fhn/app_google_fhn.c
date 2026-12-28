/*********************************************************************************************
    *   Filename        : app_google_fhn.c

    *   Description     :

    *   Author          :

    *   Email           :

    *   Last modifiled  : 2026-01-21 10:09

    *   Copyright:(c)JIELI  2026-2031  @ , All Rights Reserved.
*********************************************************************************************/
#include <stdlib.h>
#include "msg.h"
#include "includes.h"
#include "app_config.h"
#include "app_action.h"
#include "btcontroller_config.h"
#include "bt_controller_include/btctrler_task.h"
#include "bt_include/avctp_user.h"
#include "bt_include/btstack_task.h"
#include "app_power_mg.h"
#include "app_comm_bt.h"
#include "sys_timer.h"
#include "gpio.h"
#include "app_modules.h"
#include "led_control.h"
#include "common_uart_control.h"
#include "app_comm_proc.h"
#include "user_cfg.h"
#include "ble_google_fhn.h"
#include "cpu_debug.h"
#include "my_malloc.h"
#if TCFG_NORMAL_SET_DUT_MODE_API
#include "ble_test_api.h"
#endif
#if RCSP_BTMATE_EN
#include "rcsp_bluetooth.h"
#endif
#include "gfps_platform_api.h"

#define  LE_DEBUG_TIMER_INFO    0


#if (CONFIG_APP_GOOGLE_FHN)  || (CONFIG_APP_FMY_FHN_DUAL)

#define LOG_TAG_CONST       GOOGLE_FHN
#define LOG_TAG             "[GOOGLE_FHN]"
#define LOG_ERROR_ENABLE
#define LOG_DEBUG_ENABLE
#define LOG_INFO_ENABLE
/* #define LOG_DUMP_ENABLE */
#define LOG_CLI_ENABLE
#include "log.h"

static u8 google_fhn_is_active = 0;
static const ble_init_cfg_t google_fhn_data_config = {
    .same_address = 0,
    .appearance = 0,
    .bt_ble_init = google_fhn_bt_ble_init,
    .ble_profile_init = google_fhn_ble_profile_init,
    .bt_ble_exit = google_fhn_bt_ble_exit,
    .ble_module_enable = google_fhn_ble_module_enable,
};

#if APP_SWITCH_MODE_EN
static uint8_t google_fhn_exit_app;
#endif

static void google_fhn_timer_test_handle(void *priv)
{
#if LE_DEBUG_TIMER_INFO
    log_info("timer_1s");
    static u8 cnt = 0;
    if (++cnt % 5 == 0) {
    }
#endif
}


void fhn_state_idle_set_active(uint8_t active)
{
    google_fhn_is_active = active;
}
//---------------------------------------------------------------------
extern void fhn_sound_set_effect(u8 cnt_on, u8 cnt_10ms);
static void google_fhn_set_soft_poweroff(void)
{
    log_info("google_fhn_set_soft_poweroff\n");
#if (TCFG_LOWPOWER_PATTERN == SOFT_MODE)
    google_fhn_is_active = 1;
#endif
    //必须先主动断开蓝牙链路,否则要等链路超时断开
    btstack_ble_exit(0);
    //延时，确保BT退出链路断开
    fhn_sound_set_effect(3, 10);

#if 0
    if (is_connected) {
#if (TCFG_LOWPOWER_PATTERN == SOFT_MODE)
        //soft 方式非必须等链路断开
        sys_timeout_add((void *)POWER_EVENT_POWER_SOFTOFF, (void *)app_power_event_to_user, WAIT_DISCONN_TIME_MS);
#elif (TCFG_LOWPOWER_PATTERN == SOFT_BY_POWER_MODE)
        //must wait disconn
        app_power_soft.wait_disconn = 1;
#endif
    } else
#endif
    {
        app_power_set_soft_poweroff(NULL);
    }
}
/*************************************************************************************************/
/*!
 *  \brief      app bt  start
 *
 *  \param      [in]
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
static void google_fhn_bt_start()
{
    u32 sys_clk =  clk_get("sys");
    bt_pll_para(TCFG_CLOCK_OSC_HZ, sys_clk, 0, 0);
    log_info("1");
    btstack_ble_start_before_init(&google_fhn_data_config, 0);

    btstack_init();
}

/*************************************************************************************************/
/*************************************************************************************************/
/*!
 *  \brief      app bt exit
 *
 *  \param      [in]
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
static void google_fhn_bt_exit()
{
    log_info("bt_exit_start");
    ble_module_enable(0);
    os_time_dly(20);
    btstack_ble_exit(0);
    log_info("bt_exit_end");
}

LP_RUNCODE_AT(.lp_running.app.text)
_NOINLINE_
static void google_fhn_run_loop(void)
{
    int msg[4] = {0};
    while (1) {
        get_msg(sizeof(msg) / sizeof(int), msg);
        app_comm_process_handler(msg);
#if APP_SWITCH_MODE_EN
        if (google_fhn_exit_app) {
            google_fhn_exit_app = 0;
            fhn_device_deinit();
            google_fhn_bt_exit();
            break;
        }
#endif
    }
}

/*************************************************************************************************/
/*!
 *  \brief      app start
 *
 *  \param      [in]
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
static void google_fhn_app_start()
{
    log_info("=======================================");
    log_info("-----------google fhn demo-------------");
    log_info("=======================================");
    log_info("app_file: %s", __FILE__);

    clk_set("sys", TCFG_CLOCK_SYS_HZ);
    clk_set("lsb", TCFG_CLOCK_LSB_HZ);
    clk_set("sfc", TCFG_CLOCK_SFC_HZ);

    clock_bt_init();
    google_fhn_bt_start();

#if TCFG_LED_ENABLE
    led_operate(LED_INIT_FLASH);
#endif

    // 配置一个通用串口做ble2uart or uart2ble
#if TCFG_COMMON_UART_ENABLE
    common_uart_init(TCFG_COMMON_UART_BAUDRATE, COMMON_UART_TX_PIN, COMMON_UART_RX_PIN);
#endif

#if LE_DEBUG_TIMER_INFO
    sys_timer_add(0, google_fhn_timer_test_handle, 1000);
#endif

    google_fhn_run_loop();

}
/*************************************************************************************************/
/*!
 *  \brief      app 状态机处理
 *
 *  \param      [in]
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
static int google_fhn_state_machine(struct application *app, enum app_state state, struct intent *it)
{
    switch (state) {
    case APP_STA_CREATE:
        break;

    case APP_STA_START:
        if (!it) {
            break;
        }
        switch (it->action) {
        case ACTION_GOOGLE_FHN_MAIN:
            google_fhn_app_start();
            break;
        }
        break;

    case APP_STA_PAUSE:
        break;

    case APP_STA_RESUME:
        break;

    case APP_STA_STOP:
        break;

    case APP_STA_DESTROY:
        log_info("APP_STA_DESTROY\n");
        break;
    }

    return 0;
}

/*************************************************************************************************/
/*!
 *  \brief      hci 事件处理
 *
 *  \param      [in]
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
static int google_fhn_bt_hci_event_handler(struct bt_event *bt)
{
    //对应原来的蓝牙连接上断开处理函数  ,bt->value=reason
    log_info("----%s reason %x %x", __FUNCTION__, bt->event, bt->value);
    bt_comm_ble_hci_event_handler(bt);
    return 0;
}

/*************************************************************************************************/
/*!
 *  \brief      bt 连接状态处理
 *
 *  \param      [in]
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
static int google_fhn_bt_connction_status_event_handler(struct bt_event *bt)
{
    log_info("----%s %d", __FUNCTION__, bt->event);
    bt_comm_ble_status_event_handler(bt);
    return 0;
}

/*************************************************************************************************/
/*!
 *  \brief      按键事件处理
 *
 *  \param      [in]
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
static void google_fhn_key_event_handler(struct sys_event *event)
{
    if (event->arg == (void *)DEVICE_EVENT_FROM_KEY) {
        u8 event_type = 0;
        u8 key_value = 0;

        event_type = event->u.key.event;
        key_value = event->u.key.value;
        log_info("app_key_evnet: %d,%d\n", event_type, key_value);

// dut api test
#if TCFG_NORMAL_SET_DUT_MODE_API
        ble_dut_mode_key_handle(event_type, key_value);
        return;
#endif

        //if (event_type == KEY_EVENT_TRIPLE_CLICK && key_value == TCFG_ADKEY_VALUE0) {
        /* app_power_event_to_user(POWER_EVENT_POWER_SOFTOFF); */
        /* return; */
        /* } */

#if TCFG_SYS_LVD_EN
        if (event_type == KEY_EVENT_DOUBLE_CLICK && key_value == TCFG_ADKEY_VALUE3) {
            static u8 test_low_power_flag = 0;
            test_low_power_flag = ~test_low_power_flag;
            if (test_low_power_flag) {
                app_power_set_lvd(6000);
            } else {
                app_power_set_lvd(3300);
            }
            return;
        }
#endif

#if APP_SWITCH_MODE_EN
        if (event_type == KEY_EVENT_TRIPLE_CLICK && key_value == TCFG_ADKEY_VALUE0) {
            if (!get_gfps_pair_state()) {
                google_fhn_exit_app = 1;
                log_info("do exit fhn app");
            }
        }
#endif

        google_fhn_key_deal_test(event_type, key_value);
    }
}

/*************************************************************************************************/
/*!
 *  \brief      app 事件处理
 *
 *  \param      [in]
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
static int google_fhn_event_handler(struct application *app, struct sys_event *event)
{
    switch (event->type) {
    case SYS_GFPS_EVENT:
        log_info(">>>SYS_GFPS_EVENT: 0x%x", event->u.gfps.event);
        fhn_set_clock_high_en(1);
        gfps_task_event_deal(event->u.gfps.event, event->u.gfps.buffer, event->u.gfps.buffer_size);
        fhn_set_clock_high_en(0);
        return 0;
    case SYS_KEY_EVENT:
        google_fhn_key_event_handler(event);
        return 0;

    case SYS_BT_EVENT:
        if ((u32)event->arg == SYS_BT_EVENT_TYPE_CON_STATUS) {
            google_fhn_bt_connction_status_event_handler(&event->u.bt);
        } else if ((u32)event->arg == SYS_BT_EVENT_TYPE_HCI_STATUS) {
            google_fhn_bt_hci_event_handler(&event->u.bt);
        }
        return 0;

    case SYS_DEVICE_EVENT:
        if ((u32)event->arg == DEVICE_EVENT_FROM_POWER) {
            return app_power_event_handler(&event->u.dev, google_fhn_set_soft_poweroff);
        }
        return 0;

    default:
        return FALSE;
    }
    return FALSE;
}

static const struct application_operation app_google_fhn_ops = {
    .state_machine  = google_fhn_state_machine,
    .event_handler 	= google_fhn_event_handler,
};

/*
 * 注册AT Module模式
 */
REGISTER_APPLICATION(app_google_fhn) = {
    .name 	= "google_fhn",
    .action	= ACTION_GOOGLE_FHN_MAIN,
    .ops    = &app_google_fhn_ops,
    .state  = APP_STA_DESTROY,
};

/*************************************************************************************************/
/*!
 *  \brief      注册控制是否允许系统进入sleep状态
 *
 *  \param      [in]
 *
 *  \return     1--可以进入sleep  0--不允许
 *
 *  \note
 */
/*************************************************************************************************/
LP_RUNCODE_AT(.lp_running.query.text)
static u8 google_fhn_state_idle_query(void)
{
    return !google_fhn_is_active;
}

REGISTER_LP_TARGET(google_fhn_state_lp_target) = {
    .name = "google_fhn_state_deal",
    .is_idle = google_fhn_state_idle_query,
};

#endif


