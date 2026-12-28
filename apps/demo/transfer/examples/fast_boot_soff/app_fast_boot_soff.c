/*********************************************************************************************
    *   Filename        : app_fast_boot_soff.c

    *   Description     :

    *   Author          :

    *   Email           :

    *   Last modifiled  : 2026-1-12 10:09

    *   Copyright:(c)JIELI  2023-2031  @ , All Rights Reserved.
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
#include "ble_fast_boot_soff.h"
#include "cpu_debug.h"
#include "my_malloc.h"
#if TCFG_NORMAL_SET_DUT_MODE_API
#include "ble_test_api.h"
#endif
#if RCSP_BTMATE_EN
#include "rcsp_bluetooth.h"
#endif
#include "rtc/rtc_dev.h"

/* #define _IIC_USE_HW // 注释则使用软件iic */
#define  LE_DEBUG_TIMER_INFO    0


#if (CONFIG_APP_FAST_BOOT_SOFF)
#define LOG_TAG_CONST       FAST_BOOT_SOFF
#define LOG_TAG             "[fast-boot-soff]"
#define LOG_ERROR_ENABLE
#define LOG_DEBUG_ENABLE
#define LOG_INFO_ENABLE
/* #define LOG_DUMP_ENABLE */
#define LOG_CLI_ENABLE
#include "log.h"

static u8 fast_boot_soff_is_active = 0;
static const ble_init_cfg_t fast_boot_soff_data_config = {
    .same_address = 0,
    .appearance = 0,
    .ble_profile_init = comm_ble_profile_init,
    .bt_ble_init  = fast_boot_soff_bt_ble_init,
    .bt_ble_before_start_init = fast_boot_soff_bt_ble_before_start_init,
    .bt_ble_exit = fast_boot_soff_bt_ble_exit,
    .ble_module_enable = fast_boot_soff_ble_module_enable,
};

static void le_timer_test_handle(void *priv)
{
#if LE_DEBUG_TIMER_INFO
    log_info("timer_1s");
    static u8 cnt = 0;
    if (++cnt % 5 == 0) {
    }
#endif
}
static volatile u8 timer_wakeup_id;
static void fast_boot_soff_timer_handle(void)
{
    putchar('W');
    app_power_event_to_user(POWER_EVENT_POWER_SOFTOFF);

}
//---------------------------------------------------------------------
static void fast_boot_soff_set_soft_poweroff(void)
{
    log_info("fast_boot_soff_set_soft_poweroff\n");
    rtc_lptmr_wakeup_enable(1000 * 10); // 10s定时唤醒
    if (timer_wakeup_id) {
        sys_timer_del(timer_wakeup_id);
    }

#if (TCFG_LOWPOWER_PATTERN == SOFT_MODE)
    fast_boot_soff_is_active = 1;
#endif
    //必须先主动断开蓝牙链路,否则要等链路超时断开
    btstack_ble_exit(0);
    //延时，确保BT退出链路断开

    if (ble_comm_dev_is_connected(GATT_ROLE_SERVER) || ble_comm_dev_is_connected(GATT_ROLE_CLIENT)) {
#if (TCFG_LOWPOWER_PATTERN == SOFT_MODE)
        //soft 方式非必须等链路断开
        sys_timeout_add((void *)POWER_EVENT_POWER_SOFTOFF, (void *)app_power_event_to_user, WAIT_DISCONN_TIME_MS);
#elif (TCFG_LOWPOWER_PATTERN == SOFT_BY_POWER_MODE)
        //must wait disconn
        app_power_soft.wait_disconn = 1;
#endif
    } else {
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
static void fast_boot_soff_bt_start()
{
    u32 sys_clk =  clk_get("sys");
    bt_pll_para(TCFG_CLOCK_OSC_HZ, sys_clk, 0, 0);
    /* bt_osc_offset_ext_save(-15); // 10pF晶振 */

    btstack_ble_start_before_init(&fast_boot_soff_data_config, 0);

    btstack_init();
}

/*************************************************************************************************/
LP_RUNCODE_AT(.lp_running.app.text)
_NOINLINE_
static void fast_boot_soff_run_loop(void)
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
static void fast_boot_soff_app_start()
{
    log_info("=======================================");
    log_info("-----------fast boot demo-------------");
    log_info("=======================================");
    log_info("app_file: %s", __FILE__);

    clk_set("sys", TCFG_CLOCK_SYS_HZ);
    clk_set("lsb", TCFG_CLOCK_LSB_HZ);
    clk_set("sfc", TCFG_CLOCK_SFC_HZ);

    clock_bt_init();
    fast_boot_soff_bt_start();

#if TCFG_LED_ENABLE
    led_operate(LED_INIT_FLASH);
#endif

    // 配置一个通用串口做ble2uart or uart2ble
#if TCFG_COMMON_UART_ENABLE
    common_uart_init(TCFG_COMMON_UART_BAUDRATE, COMMON_UART_TX_PIN, COMMON_UART_RX_PIN);
#endif

#if LE_DEBUG_TIMER_INFO
    sys_timer_add(0, le_timer_test_handle, 1000);
#endif

    timer_wakeup_id = sys_timeout_add(NULL, (void *)fast_boot_soff_timer_handle, 1000 * 10);

    fast_boot_soff_run_loop();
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
static int fast_boot_soff_state_machine(struct application *app, enum app_state state, struct intent *it)
{
    switch (state) {
    case APP_STA_CREATE:
        break;

    case APP_STA_START:
        if (!it) {
            break;
        }
        switch (it->action) {
        case ACTION_FAST_BOOT_SOFF_MAIN:
            fast_boot_soff_app_start();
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
static int fast_boot_soff_bt_hci_event_handler(struct bt_event *bt)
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
static int fast_boot_soff_bt_connction_status_event_handler(struct bt_event *bt)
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
static void fast_boot_soff_key_event_handler(struct sys_event *event)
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

        if (event_type == KEY_EVENT_TRIPLE_CLICK && key_value == TCFG_ADKEY_VALUE0) {
            app_power_event_to_user(POWER_EVENT_POWER_SOFTOFF);
            return;
        }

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

        fast_boot_soff_key_deal_test(event_type, key_value);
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
static int fast_boot_soff_event_handler(struct application *app, struct sys_event *event)
{
    switch (event->type) {
    case SYS_KEY_EVENT:
        fast_boot_soff_key_event_handler(event);
        return 0;

    case SYS_BT_EVENT:
        if ((u32)event->arg == SYS_BT_EVENT_TYPE_CON_STATUS) {
            fast_boot_soff_bt_connction_status_event_handler(&event->u.bt);
        } else if ((u32)event->arg == SYS_BT_EVENT_TYPE_HCI_STATUS) {
            fast_boot_soff_bt_hci_event_handler(&event->u.bt);
        }
        return 0;

    case SYS_DEVICE_EVENT:
        if ((u32)event->arg == DEVICE_EVENT_FROM_POWER) {
            return app_power_event_handler(&event->u.dev, fast_boot_soff_set_soft_poweroff);
        }
        return 0;

    default:
        return FALSE;
    }
    return FALSE;
}

/* static int iic_read_sensor(void) */
/* { */
/* struct iic_master_config iic_config = { */
/* .role = IIC_MASTER, */
/* .scl_io = IO_PORTB_00, */
/* .sda_io = IO_PORTB_01, */
/* .io_mode = PORT_INPUT_PULLUP_10K,   // 上拉或浮空 */
/* .hdrive = PORT_DRIVE_STRENGT_2p4mA, // 0:2.4MA, 1:8MA, 2:26.4MA, 3:40MA */
/* .master_frequency = 1000*400,       //软件iic频率不准(hz) */
/* .io_filter = 1,    //软件无效 */
/* .ie_en = 1,        // */
/* .irq_priority = 3, //优先级 */
/* }; */
/* enum iic_state_enum iic_state = iic_init(0, &iic_config); */
/* if (iic_state == IIC_OK) { */
/* log_info("iic master init ok"); */
/* } else { */
/* log_info("iic master init fail"); */
/* return 0; */
/* } */
/* u8 wbuf[32], rbuf[32]; */
/* u8 dev_addr = 0xA0;   // 设备地址 */
/* u8 reg_addr = 0x66;   // 寄存器地址 */
/* u8 retry_cnt = 10; */
/* int ret_len; */
/* memset(wbuf, 0x00, sizeof(wbuf)); */
/* memset(rbuf, 0xFF, sizeof(rbuf)); */
/* ret_len = i2c_master_read_nbytes_from_device_reg(0, dev_addr, &reg_addr, 1, rbuf, 31); */
/* log_info("%s[len:%d]", __func__, ret_len); */
/* if(ret_len > 0){ */
/* put_buf(rbuf, ret_len); */
/* } */
/* return ret_len; */
/* } */

/* iic读取胎压传感器数据 */
/* int Tire_Pressure_sensor(void) { */
/* log_info("%s", __func__); */
/* iic_read_sensor(); */
/* return 0; */
/* } */


static const struct application_operation app_fast_boot_soff_ops = {
    .state_machine  = fast_boot_soff_state_machine,
    .event_handler 	= fast_boot_soff_event_handler,
};

/*
 * 注册AT Module模式
 */
REGISTER_APPLICATION(app_fast_boot_soff) = {
    .name 	= "fast_boot_soff",
    .action	= ACTION_FAST_BOOT_SOFF_MAIN,
    .ops 	= &app_fast_boot_soff_ops,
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
static u8 fast_boot_soff_state_idle_query(void)
{
    return !fast_boot_soff_is_active;
}

REGISTER_LP_TARGET(fast_boot_soff_state_lp_target) = {
    .name = "fast_boot_soff_state_deal",
    .is_idle = fast_boot_soff_state_idle_query,
};

#endif

