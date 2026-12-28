/*********************************************************************************************
    *   Filename        : app_fmy_fhn_dual.c

    *   Description     :

    *   Author          :

    *   Email           :

    *   Last modifiled  : 2026-05-06 10:46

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
#include "cpu_debug.h"
#include "my_malloc.h"
#if TCFG_NORMAL_SET_DUT_MODE_API
#include "ble_test_api.h"
#endif
#if RCSP_BTMATE_EN
#include "rcsp_bluetooth.h"
#endif
#include "ble_fmy_fhn_dual.h"

#define  LE_DEBUG_TIMER_INFO    0

#if (CONFIG_APP_FMY_FHN_DUAL)

#define LOG_TAG_CONST       FMY_FHN_DUAL
#define LOG_TAG             "[FMY_FHN_DUAL]"
#define LOG_ERROR_ENABLE
#define LOG_DEBUG_ENABLE
#define LOG_INFO_ENABLE
/* #define LOG_DUMP_ENABLE */
#define LOG_CLI_ENABLE
#include "log.h"

/*******************************************************/
/* 苹果fmy引用函数 */
extern void fmy_state_idle_set_active(uint8_t active);
extern int sensor_uart_init(void);
extern void clr_wdt(void);
void fmna_state_machine_event_handle(void *event);
/*******************************************************/
/* 谷歌fhn引用函数 */
extern int fhn_set_clock_high_en(uint8_t enable);
extern void gfps_task_event_deal(u32 event, void *buffer, uint16_t buffer_size);
/*******************************************************/

static const ble_init_cfg_t fmy_fhn_dual_data_config = {
    .same_address = 0,
    .appearance = 0,
    .bt_ble_init = fmy_fhn_dual_bt_ble_init,
    .ble_profile_init = NULL,
    .bt_ble_exit = fmy_fhn_dual_bt_ble_exit,
    .ble_module_enable = fmy_fhn_dual_ble_module_enable,
};

static void fmy_fhn_dual_timer_test_handle(void *priv)
{
#if LE_DEBUG_TIMER_INFO
    log_info("timer_1s");
    static u8 cnt = 0;
    if (++cnt % 5 == 0) {
    }
#endif
}

//---------------------------------------------------------------------
static void fmy_fhn_dual_set_soft_poweroff(void)
{
    log_info("fmy_fhn_dual_set_soft_poweroff\n");

    //必须先主动断开蓝牙链路,否则要等链路超时断开
    btstack_ble_exit(0);
    //延时，确保BT退出链路断开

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
static void fmy_fhn_dual_bt_start()
{
    u32 sys_clk =  clk_get("sys");
    bt_pll_para(TCFG_CLOCK_OSC_HZ, sys_clk, 0, 0);
    log_info("1");
    btstack_ble_start_before_init(&fmy_fhn_dual_data_config, 0);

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
static void fmy_fhn_dual_bt_exit()
{
    log_info("bt_exit_start");
    ble_module_enable(0);
    os_time_dly(20);
    btstack_ble_exit(0);
    log_info("bt_exit_end");
}

LP_RUNCODE_AT(.lp_running.app.text)
_NOINLINE_
static void fmy_fhn_dual_run_loop(void)
{
    int msg[4] = {0};
    while (1) {
        get_msg(sizeof(msg) / sizeof(int), msg);
        app_comm_process_handler(msg);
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
static void fmy_fhn_dual_app_start()
{
    log_info("=======================================");
    log_info("-----------fmy fhn dual demo-------------");
    log_info("=======================================");
    log_info("app_file: %s", __FILE__);

    clk_set("sys", TCFG_CLOCK_SYS_HZ);
    clk_set("lsb", TCFG_CLOCK_LSB_HZ);
    clk_set("sfc", TCFG_CLOCK_SFC_HZ);

    clock_bt_init();
    fmy_fhn_dual_bt_start();

#if TCFG_LED_ENABLE
    led_operate(LED_INIT_FLASH);
#endif

    // 配置一个通用串口做ble2uart or uart2ble
#if TCFG_COMMON_UART_ENABLE
    common_uart_init(TCFG_COMMON_UART_BAUDRATE, COMMON_UART_TX_PIN, COMMON_UART_RX_PIN);
#endif

#if LE_DEBUG_TIMER_INFO
    sys_timer_add(0, fmy_fhn_dual_timer_test_handle, 1000);
#endif

    /* SENSOR UART使能 */
#if FMY_DEBUG_SENSOR_TO_UART_ENBALE
    sensor_uart_init();
#endif

    fmy_state_idle_set_active(false);

    fmy_fhn_dual_run_loop();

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
static int fmy_fhn_dual_state_machine(struct application *app, enum app_state state, struct intent *it)
{
    switch (state) {
    case APP_STA_CREATE:
        break;

    case APP_STA_START:
        if (!it) {
            break;
        }
        switch (it->action) {
        case ACTION_FMY_FHN_DUAL_MAIN:
            fmy_fhn_dual_app_start();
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
static int fmy_fhn_dual_bt_hci_event_handler(struct bt_event *bt)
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
static int fmy_fhn_dual_bt_connction_status_event_handler(struct bt_event *bt)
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
static void fmy_fhn_dual_key_event_handler(struct sys_event *event)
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

        fmy_fhn_dual_key_deal_test(event_type, key_value);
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
static int fmy_fhn_dual_event_handler(struct application *app, struct sys_event *event)
{
    switch (event->type) {
    case SYS_GFPS_EVENT:
        log_info(">>>SYS_GFPS_EVENT: 0x%x", event->u.gfps.event);
        fhn_set_clock_high_en(1);
        gfps_task_event_deal(event->u.gfps.event, event->u.gfps.buffer, event->u.gfps.buffer_size);
        fhn_set_clock_high_en(0);
        return 0;

    case SYS_FMNA_EVENT:
        log_info(">>>SYS_FMNA_EVENT_START: %02x, %08x", event->u.fmna.event, (int)event->u.fmna.handler);
        clr_wdt();
        fmna_state_machine_event_handle(&event->u.fmna);
        clr_wdt();
        log_info(">>>SYS_FMNA_EVENT_END: %02x, %08x", event->u.fmna.event, (int)event->u.fmna.handler);
        break;

    case SYS_KEY_EVENT:
        fmy_fhn_dual_key_event_handler(event);
        return 0;

    case SYS_BT_EVENT:
        if ((u32)event->arg == SYS_BT_EVENT_TYPE_CON_STATUS) {
            fmy_fhn_dual_bt_connction_status_event_handler(&event->u.bt);
        } else if ((u32)event->arg == SYS_BT_EVENT_TYPE_HCI_STATUS) {
            fmy_fhn_dual_bt_hci_event_handler(&event->u.bt);
        }
        return 0;

    case SYS_DEVICE_EVENT:
        if ((u32)event->arg == DEVICE_EVENT_FROM_POWER) {
            return app_power_event_handler(&event->u.dev, fmy_fhn_dual_set_soft_poweroff);
        }
#if FMY_PRODUCT_TEST_MODE
        else if ((uint32_t)event->arg == DEVICE_EVENT_FROM_FMY_PRODUCT_TEST) {
            log_info("fmy product test cmd: 0x%x ", event->u.dev.event);
            fmy_product_test_ota_handler(event->u.dev.event, event->u.dev.value);
        }
#endif
        return 0;

    default:
        return FALSE;
    }
    return FALSE;
}

static const struct application_operation app_fmy_fhn_dual_ops = {
    .state_machine  = fmy_fhn_dual_state_machine,
    .event_handler 	= fmy_fhn_dual_event_handler,
};

/*
 * 注册AT Module模式
 */
REGISTER_APPLICATION(app_fmy_fhn_dual) = {
    .name 	= "fmy_fhn_dual",
    .action	= ACTION_FMY_FHN_DUAL_MAIN,
    .ops    = &app_fmy_fhn_dual_ops,
    .state  = APP_STA_DESTROY,
};

#endif



