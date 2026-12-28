/*********************************************************************************************
    *   Filename        : ble_trans.c

    *   Description     :

    *   Author          :

    *   Email           : zh-jieli.com

    *   Last modifiled  : 2024

    *   Copyright:(c)JIELI  2023-2035  @ , All Rights Reserved.
*********************************************************************************************/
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
#include <stdlib.h>
#include "app_modules.h"
#include "led_control.h"
#include "common_uart_control.h"
#include "user_cfg.h"
#include "ble_fmy_fhn_dual.h"

#if (CONFIG_APP_FMY_FHN_DUAL)

#if 1
#define log_info(x, ...)  printf("[BLE_FMY_FHN_DUAL]" x "\r\n", ## __VA_ARGS__)
#define log_info_hexdump  put_buf

#else
#define log_info(...)
#define log_info_hexdump(...)
#endif

//当前配网状态
#define APP_NO_PAIRED_STATE     0x00
#define APPLE_FMY_PAIRED_DONE   0x01
#define GOOGLE_FHN_PAIRED_DONE  0x02

/*******************************************************/
/* 苹果fmy引用函数 */
extern void fmy_bt_ble_exit(void);
extern void apple_fmy_common_init(void);
extern void apple_fmy_protocol_init(void);
extern int fmy_enable(bool en);
extern void fmy_info_save_before_factory_reset(void);
extern void fmna_plaform_reset_config(void);
/*******************************************************/
/* 谷歌fhn引用函数 */
extern void google_fhn_bt_ble_exit(void);
extern void google_fhn_protocol_init(void);
extern void fhn_factory_reset_test(void *priv);
extern void fhn_sound_set_effect(u8 cnt_on, u8 cnt_10ms);
/*******************************************************/

/*************************************************************************************************/
/*!
 *  \brief      模块初始化
 *
 *  \param      [in]
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
void fmy_fhn_dual_bt_ble_init(void)
{
    log_info("%s", __FUNCTION__);
    log_info("ble_file: %s", __FILE__);

    u8 protocol_init_state = APP_NO_PAIRED_STATE;
    syscfg_read(CFG_LAST_SW_APP_ID, (uint8_t *)&protocol_init_state, sizeof(protocol_init_state));

    apple_fmy_common_init();

    if ((protocol_init_state == APPLE_FMY_PAIRED_DONE) || (protocol_init_state == APP_NO_PAIRED_STATE)) {
        apple_fmy_protocol_init();
    }

    if ((protocol_init_state == GOOGLE_FHN_PAIRED_DONE) || (protocol_init_state == APP_NO_PAIRED_STATE)) {
        google_fhn_protocol_init();
    }
}

/*************************************************************************************************/
/*!
 *  \brief      协议栈初始化前调用
 *
 *  \param      [in]
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
void fmy_fhn_dual_bt_ble_before_start_init(void)
{
    log_info("%s", __FUNCTION__);
}

/*************************************************************************************************/
/*!
 *  \brief      模块退出
 *
 *  \param      [in]
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
void fmy_fhn_dual_bt_ble_exit(void)
{
    log_info("%s\n", __FUNCTION__);

    u8 protocol_init_state = APP_NO_PAIRED_STATE;
    syscfg_read(CFG_LAST_SW_APP_ID, (uint8_t *)&protocol_init_state, sizeof(protocol_init_state));

    if ((protocol_init_state == APPLE_FMY_PAIRED_DONE) || (protocol_init_state == APP_NO_PAIRED_STATE)) {
        fmy_bt_ble_exit();
    }

    if ((protocol_init_state == GOOGLE_FHN_PAIRED_DONE) || (protocol_init_state == APP_NO_PAIRED_STATE)) {
        google_fhn_bt_ble_exit();
    }
}

/*************************************************************************************************/
/*!
 *  \brief      模块启动使能
 *
 *  \param      [in]
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
void fmy_fhn_dual_ble_module_enable(uint8_t en)
{
    log_info("%s\n", __FUNCTION__);
}

/*************************************************************************************************/
/*!
 *  \brief      按键处理模块
 *
 *  \param      [in]
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
void fmy_fhn_dual_key_deal_test(uint8_t key_type, uint8_t key_value)
{
    log_info(">>>>>>>>>> google_fhn key test %d %d", key_type, key_value);
    if (key_value ==  TCFG_ADKEY_VALUE0) {
        switch (key_type) {
        case KEY_EVENT_CLICK:
            break;
        case KEY_EVENT_DOUBLE_CLICK:
            break;
        case KEY_EVENT_TRIPLE_CLICK:
            break;
        case KEY_EVENT_FOURTH_CLICK:
            //双findmy系统记录配网状态
            u8 protocol_init_state = APP_NO_PAIRED_STATE;
            syscfg_write(CFG_LAST_SW_APP_ID, (uint8_t *)&protocol_init_state, sizeof(protocol_init_state));
            log_info(">>>test to reset accessory");
            //恢复苹果fmy出厂设置
            fmy_info_save_before_factory_reset();
            fmna_plaform_reset_config();
            //恢复谷歌fhn出厂设置
            fhn_sound_set_effect(1, 100);
            sys_timeout_add(NULL, fhn_factory_reset_test, 100);
            break;
        case KEY_EVENT_LONG:
            printf("####################### gfps power off");
            app_power_event_to_user(POWER_EVENT_POWER_SOFTOFF);
            break;
        }
    }
}
#endif
