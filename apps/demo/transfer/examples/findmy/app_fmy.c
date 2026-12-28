/*********************************************************************************************
    *   Filename        : app_fmy.c

    *   Description     :

    *   Author          : YH

    *   Email           : zh-jieli.com

    *   Last modifiled  : 2025-09-12 10:48

    *   Copyright:(c)JIELI  2011-2026  @ , All Rights Reserved.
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
#include "rcsp_bluetooth.h"
#include "rcsp_user_update.h"
#include "app_comm_bt.h"
#include "ble_fmy_sensor_uart.h"
#include "ble_fmy.h"
#include "ble_fmy_fmna.h"
#include "app_ble_spp_api.h"

#define LOG_TAG_CONST       FINDMY
#define LOG_TAG             "[APP_FMY]"
#define LOG_ERROR_ENABLE
#define LOG_DEBUG_ENABLE
#define LOG_INFO_ENABLE
/* #define LOG_DUMP_ENABLE */
#define LOG_CLI_ENABLE
#include "log.h"


#if (CONFIG_APP_FINDMY) || (CONFIG_APP_FMY_FHN_DUAL)

#define  LE_DEBUG_TIMER_INFO    0

static const ble_init_cfg_t fmy_data_ble_config = {
    .same_address = 0,
    .appearance = 0,
    .ble_profile_init = NULL,
    .bt_ble_init  = fmy_bt_ble_init,
    .bt_ble_before_start_init = fmy_bt_ble_before_start_init,
    .bt_ble_exit = fmy_bt_ble_exit,
    .ble_module_enable = fmy_ble_module_enable,
};

#if APP_SWITCH_MODE_EN
static uint8_t fmy_exit_app;
#endif
//---------------------------------------------------------------------
void fmy_state_idle_set_active(uint8_t active)
{
    __fydata->is_app_fmy_active = active;
}

/*************************************************************************************************/
/*!
 *  \brief      进入软关机
 *
 *  \param      [in]
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
static void fmy_set_soft_poweroff(void)
{
    log_info("fmy_set_soft_poweroff");

#if (TCFG_LOWPOWER_PATTERN == SOFT_MODE)
    fmy_state_idle_set_active(true);
#endif

    //必须先主动断开蓝牙链路,否则要等链路超时断开
    btstack_ble_exit(0);

    if (ble_fmy_get_con_handle()) {
#if (TCFG_LOWPOWER_PATTERN == SOFT_MODE)
        //soft 方式非必须等链路断开
        sys_timeout_add(NULL, app_power_set_soft_poweroff, WAIT_DISCONN_TIME_MS);
#elif (TCFG_LOWPOWER_PATTERN == SOFT_BY_POWER_MODE)
        //must wait disconn
        app_power_soft.wait_disconn = 1;
#endif
    } else {
        app_power_set_soft_poweroff(NULL);
    }
}

static void fmy_timer_handle_test(void)
{
    log_info("not_bt");
    //	mem_stats();//see memory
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
static void fmy_bt_start()
{
    u32 sys_clk =  clk_get("sys");
    bt_pll_para(TCFG_CLOCK_OSC_HZ, sys_clk, 0, 0);
    /* bt_osc_offset_ext_save(-15); // 10pF晶振 */

    btstack_ble_start_before_init(&fmy_data_ble_config, 0);

    btstack_init();
}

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
static void fmy_bt_exit()
{
    int cnt = 5;
    log_info("%s\n", __FUNCTION__);
    fmna_connection_disconnect_all();
    while (cnt--) {
        if (app_ble_get_hdl_con_handle(fmy_ble_hdl) \
            || app_ble_get_hdl_con_handle(fmy_second_ble_hdl)) {
            log_info("wait disconnect cnt = %d\n", cnt);
            os_time_dly(10);
        } else {
            break;
        }
    }

    app_ble_hdl_free(fmy_ble_hdl);
    fmy_ble_hdl = NULL;
    app_ble_hdl_free(fmy_second_ble_hdl);
    fmy_second_ble_hdl = NULL;
    log_info("bt_exit_start");
    /* ble_comm_module_enable(0); */
    /* os_time_dly(20); */
    btstack_ble_exit(0);
    log_info("bt_exit_end");
}

_NOINLINE_
static void fmy_run_loop(void)
{
    int msg[4] = {0};
    while (1) {
        get_msg(sizeof(msg) / sizeof(int), msg);
        app_comm_process_handler(msg);
#if APP_SWITCH_MODE_EN
        if (fmy_exit_app) {
            fmy_exit_app = 0;
            fmy_fmna_deinit();
            __fydata->enter_btstack_num = 0;
            fmy_bt_exit();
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
static void fmy_app_start()
{
    log_info("=======================================");
    log_info("-----------findmy demo-------------");
    log_info("=======================================");
    log_info("app_file: %s", __FILE__);

    wdt_init(WDT_32S);//need set long time

    clk_set("sys", TCFG_CLOCK_SYS_HZ);
    clk_set("lsb", TCFG_CLOCK_LSB_HZ);
    clk_set("sfc", TCFG_CLOCK_SFC_HZ);

    log_info("vm start address: 0x%8x", CONFIG_VM_ADDR);

    if (__fydata->enter_btstack_num == 0) {
        __fydata->enter_btstack_num = 1;
        clock_bt_init();
        fmy_bt_start();
    }

#if TCFG_LED_ENABLE
    led_operate(LED_INIT_FLASH);
#endif

#if LE_DEBUG_TIMER_INFO
    sys_timer_add(0, fmy_timer_handle_test, 1000);
#endif

    /* SENSOR UART使能 */
#if FMY_DEBUG_SENSOR_TO_UART_ENBALE
    sensor_uart_init();
#endif

    fmy_state_idle_set_active(false);

    fmy_run_loop();
}
/*************************************************************************************************/
/*!
 *  \brief      app 状态机处理
 *
 *  \param      [in] app ,state ,it
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
static int fmy_state_machine(struct application *app, enum app_state state, struct intent *it)
{
    switch (state) {
    case APP_STA_CREATE:
        break;
    case APP_STA_START:
        if (!it) {
            break;
        }
        switch (it->action) {
        case ACTION_FINDMY_MAIN:
            fmy_app_start();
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
 *  \param      [in] bt
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
static int fmy_bt_hci_event_handler(struct bt_event *bt)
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
static int fmy_bt_connction_status_event_handler(struct bt_event *bt)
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
static void fmy_key_event_handler(struct sys_event *event)
{
    /* uint16_t cpi = 0; */

    if (event->arg == (void *)DEVICE_EVENT_FROM_KEY) {
        uint8_t event_type = 0;
        uint8_t key_value = 0;

        event_type = event->u.key.event;
        key_value = event->u.key.value;
        log_info("app_key_evnet: %d,%d\n", event_type, key_value);

#if APP_SWITCH_MODE_EN
        if (event_type == KEY_EVENT_TRIPLE_CLICK && key_value == TCFG_ADKEY_VALUE0) {
            if (fmna_connection_is_fmna_paired() == false) {
                fmy_exit_app = 1;
                log_info("do exit fmy app");
            }
        }
#endif

        fmy_ble_key_event_handler(event_type, key_value);
    }
}

/*************************************************************************************************/
/*!
 *  \brief      app 事件处理
 *
 *  \param      [in] app, event
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
extern void clr_wdt(void);
static int fmy_event_handler(struct application *app, struct sys_event *event)
{
    switch (event->type) {
    case SYS_FMNA_EVENT:
        log_info(">>>SYS_FMNA_EVENT_START: %02x, %08x", event->u.fmna.event, (int)event->u.fmna.handler);
        clr_wdt();
        fmna_state_machine_event_handle(&event->u.fmna);
        clr_wdt();
        log_info(">>>SYS_FMNA_EVENT_END: %02x, %08x", event->u.fmna.event, (int)event->u.fmna.handler);
        break;

    case SYS_KEY_EVENT:
        fmy_key_event_handler(event);
        break;

    case SYS_BT_EVENT:
        if ((uint32_t)event->arg == SYS_BT_EVENT_TYPE_CON_STATUS) {
            fmy_bt_connction_status_event_handler(&event->u.bt);
        } else if ((uint32_t)event->arg == SYS_BT_EVENT_TYPE_HCI_STATUS) {
            fmy_bt_hci_event_handler(&event->u.bt);
        }
        break;

    case SYS_DEVICE_EVENT:
        if ((uint32_t)event->arg == DEVICE_EVENT_FROM_POWER) {
            return app_power_event_handler(&event->u.dev, fmy_set_soft_poweroff);
        }
#if FMY_PRODUCT_TEST_MODE
        else if ((uint32_t)event->arg == DEVICE_EVENT_FROM_FMY_PRODUCT_TEST) {
            log_info("fmy product test cmd: 0x%x ", event->u.dev.event);
            fmy_product_test_ota_handler(event->u.dev.event, event->u.dev.value);
        }
#endif

#if TCFG_CHARGE_ENABLE
        else if ((uint32_t)event->arg == DEVICE_EVENT_FROM_CHARGE) {
            app_charge_event_handler(&event->u.dev);
        }
#endif
        break;

    default:
        break;
    }
    return 0;
}

static const struct application_operation app_fmy_ops = {
    .state_machine  = fmy_state_machine,
    .event_handler 	= fmy_event_handler,
};

/*
 * 注册AT Module模式
 */
REGISTER_APPLICATION(app_fmy_action) = {
    .name 	= "findmy",
    .action	= ACTION_FINDMY_MAIN,
    .ops    = &app_fmy_ops,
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
static uint8_t fmy_state_idle_query(void)
{
    return !__fydata->is_app_fmy_active;
}

REGISTER_LP_TARGET(fmy_state_lp_target) = {
    .name = "fmy_state_deal",
    .is_idle = fmy_state_idle_query,
};

#endif


