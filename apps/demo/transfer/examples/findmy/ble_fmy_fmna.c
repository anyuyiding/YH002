/*********************************************************************************************
    *   Filename        : ble_fmy_fmna.c

    *   Description     :

    *   Author          : JM

    *   Email           : zh-jieli.com

    *   Last modifiled  : 2024-03-05 15:14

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
#include "gatt_common/le_gatt_common.h"
#include "gsensor/fmy/gsensor_api.h"
#include "ble_fmy.h"
#include "ble_fmy_profile.h"
#include "ble_fmy_cfg.h"
#include "ble_fmy_ota.h"
#include "ble_fmy_sensor_uart.h"
#include "ble_fmy_fmna.h"
#include "app_main.h"
#include "key.h"
#include "app_ble_spp_api.h"

#if (CONFIG_APP_FINDMY)  || (CONFIG_APP_FMY_FHN_DUAL)

#if FMY_DEBUG_PRINT_EN
#define log_info(x, ...)  printf("[BLE_FMY_FMNA]" x "\r\n", ## __VA_ARGS__)
/* #define log_info(x, ...)  r_printf("[BLE_FMY_FMNA]" x "\r\n", ## __VA_ARGS__) */
#define log_info_hexdump  put_buf

//#define tag_log log_info
#define tag_log y_printf
#define log_hex_print     printf_buf_hex

#else
#define log_info(...)
#define log_info_hexdump(...)
#define tag_log(...)
#define log_hex_print(...)
#endif

extern void swapX(const uint8_t *src, uint8_t *dst, int len);

#ifdef LED_PAIR_GAPIO_POR
u8 led_fmy_event_id;
#endif
//==================================================================================
// !!!!!重要说明事项!!!!!!
// 下列是测试findmy功能需要填入自己的token信息格式示例
// 只能被搜索，不能配对绑定连接; 如要正常使用功能需要向苹果申请自己的token信息替换写入测试

//用户申请的UID,需要修改填入
static const uint8_t fmy_serial_number[16] = USER_FMY_SERIAL_NUMBER;//JL
//用户申请的product_data,需要修改填入
static const uint8_t fmy_product_data[8] = USER_FMY_PRODUCT_DATA;//JL

//默认使用的base64的公钥key,一般不需要修改
static const char fmy_Server_Encryption_Key[] = "BJzFrd3QKbdTXTDm5dFtt6jSGxtItVsZ1bEQ6VvzFUXndM9Rjeu+PHFoM+RD8RRHblpLBU42dQcFbjmVzGuWkJY=";
static const char fmy_Signature_Verification_Key[] = "BDNMWnP9Yd82Qz+8aZI245jklBLzwP3E5doLQRh3lRcIcSCIjpeSN3a6SNxRfA+oe5xiqf7paw84QD9mnh5nVWA=";

//用户申请的token,base64格式或者hex格式,需要修改填入
#if UUID_TOKEN_IS_BASE64_MODE
static const char fmy_token_uuid_char[] = "0d9290f5-2e7d-49b1-9aab-259b93f17e0e";
static const char fmy_token_auth_char[] = "MYG/ME8CAQECAQEERzBFAiEA3hgTtFg2nTHkX4iuG1Mxk/KNUCfKv8XIe85voCqFY3YCIH/hZVR/JanIF3LmEnZrUTDb7CVWew8E+setdWaW5oVxMGwCAQICAQEEZDFiMAkCAWYCAQEEAQIwEAIBZQIBAQQIYWnfhIYBAAAwEQICAMoCAQEECAAAAAAAAAAIMBYCAgDJAgEBBA0yNjI5ODMtMjYzMTg0MBgCAWcCAQEEENzutdJeT04ym3Vw0QXUzZA=";

#else

static const uint8_t fmy_token_uuid_hex[16] = {
    0x7E, 0x23, 0x2A, 0x81, 0x13, 0xE7, 0x4F, 0xA6, 0x99, 0x2C, 0x27, 0x23, 0x94, 0x80, 0x72, 0x7A
};

static const uint8_t fmy_token_auth_hex[] = {
    0x31, 0x81, 0xBF, 0x30, 0x4F, 0x02, 0x01, 0x01, 0x02, 0x01, 0x01, 0x04, 0x47, 0x30, 0x45, 0x02,
    0x21, 0x00, 0xAC, 0xA8, 0xA6, 0x76, 0x03, 0x90, 0x51, 0x7A, 0xE3, 0x82, 0x5A, 0xF0, 0x65, 0x87,
    0x41, 0x6A, 0x83, 0x62, 0xDF, 0x1A, 0x93, 0xA4, 0x90, 0x27, 0x80, 0xA4, 0xF0, 0x2B, 0x9A, 0x72,
    0xD7, 0x56, 0x02, 0x20, 0x43, 0x51, 0xCC, 0x12, 0xA4, 0xB0, 0x21, 0xB5, 0x87, 0x9D, 0x76, 0x2C,
    0x62, 0x3E, 0xB6, 0xBA, 0x8D, 0x09, 0x21, 0x65, 0x9A, 0x91, 0x43, 0x52, 0xE5, 0x26, 0x5D, 0x0E,
    0xA3, 0x92, 0xBA, 0x26, 0x30, 0x6C, 0x02, 0x01, 0x02, 0x02, 0x01, 0x01, 0x04, 0x64, 0x31, 0x62,
    0x30, 0x09, 0x02, 0x01, 0x66, 0x02, 0x01, 0x01, 0x04, 0x01, 0x02, 0x30, 0x10, 0x02, 0x01, 0x65,
    0x02, 0x01, 0x01, 0x04, 0x08, 0x0F, 0x30, 0x3B, 0x23, 0x8C, 0x01, 0x00, 0x00, 0x30, 0x11, 0x02,
    0x02, 0x00, 0xCA, 0x02, 0x01, 0x01, 0x04, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x08,
    0x30, 0x16, 0x02, 0x02, 0x00, 0xC9, 0x02, 0x01, 0x01, 0x04, 0x0D, 0x32, 0x36, 0x32, 0x39, 0x38,
    0x33, 0x2D, 0x32, 0x36, 0x33, 0x31, 0x38, 0x34, 0x30, 0x18, 0x02, 0x01, 0x67, 0x02, 0x01, 0x01,
    0x04, 0x10, 0x90, 0x08, 0x8F, 0x05, 0x6E, 0xCE, 0x49, 0x08, 0x96, 0xDD, 0x5E, 0xE0, 0x7F, 0x70,
    0x13, 0xB8, 0x31, 0x81, 0xBE, 0x30, 0x4E, 0x02, 0x01, 0x01, 0x02, 0x01, 0x01, 0x04, 0x46, 0x30,
    0x44, 0x02, 0x20, 0x07, 0x29, 0xA0, 0x08, 0xDE, 0x65, 0xB1, 0xBB, 0xC3, 0x13, 0x3F, 0x87, 0x00,
    0xB3, 0x43, 0x44, 0x22, 0x1D, 0xEF, 0x3B, 0xD6, 0x2C, 0x9E, 0x85, 0x6B, 0x9B, 0x81, 0xE3, 0xF5,
    0x6C, 0x45, 0x8B, 0x02, 0x20, 0x3C, 0xDD, 0x99, 0xB0, 0x97, 0x33, 0xDF, 0x18, 0xD0, 0xB0, 0xDB,
    0x8F, 0xB9, 0xBC, 0xE7, 0xF7, 0xE5, 0x42, 0x72, 0xD7, 0x91, 0x64, 0x28, 0xE7, 0xD4, 0x7E, 0xEC,
    0x9B, 0xB6, 0x5D, 0x3F, 0x55, 0x30, 0x6C, 0x02, 0x01, 0x02, 0x02, 0x01, 0x01, 0x04, 0x64, 0x31,
    0x62, 0x30, 0x09, 0x02, 0x01, 0x66, 0x02, 0x01, 0x01, 0x04, 0x01, 0x02, 0x30, 0x10, 0x02, 0x01,
    0x65, 0x02, 0x01, 0x01, 0x04, 0x08, 0xE8, 0x65, 0xEA, 0x22, 0x8C, 0x01, 0x00, 0x00, 0x30, 0x11,
    0x02, 0x02, 0x00, 0xCA, 0x02, 0x01, 0x01, 0x04, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x08, 0x30, 0x16, 0x02, 0x02, 0x00, 0xC9, 0x02, 0x01, 0x01, 0x04, 0x0D, 0x32, 0x36, 0x32, 0x39,
    0x38, 0x33, 0x2D, 0x32, 0x36, 0x33, 0x31, 0x38, 0x34, 0x30, 0x18, 0x02, 0x01, 0x67, 0x02, 0x01,
    0x01, 0x04, 0x10, 0x73, 0x8E, 0x17, 0x4D, 0x87, 0xA7, 0x4A, 0xF1, 0x89, 0x4F, 0x1D, 0x4B, 0xC5,
    0x45, 0x9B, 0xF3, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};

#endif
//==================================================================================
//******************************************************************************************

static const uint16_t fmna_separated_adv_interval[] = {FMY_FMNA_SEPARATED_ADV_FAST_INTERVAL, FMY_FMNA_SEPARATED_ADV_SLOW_INTERVAL};
static const uint16_t fmna_nearby_adv_interval[] =    {FMY_FMNA_NEARBY_ADV_FAST_INTERVAL, FMY_FMNA_NEARBY_ADV_SLOW_INTERVAL};
static const uint16_t fmna_pairing_adv_interval[] =   {FMY_FMNA_PAIRING_ADV_FAST_INTERVAL, FMY_FMNA_PAIRING_ADV_SLOW_INTERVAL};

//******************************************************************************************

/* ================ gatt server 配置 ================*/
typedef struct {
    const u8 *adv_data; /*无定向广播adv包数据*/
    const u8 *rsp_data; /*无定向广播respone包数据*/
    u8  adv_data_len;   /*无定向广播adv包长度*/
    u8  rsp_data_len;   /*无定向广播respone包长度*/
    u16 adv_interval;	/*无定向广播周期,(unit:0.625ms),Range: 0x0020 to 0x4000 */
    u8  adv_auto_do: 4; /*是否gatt模块自动打开广播（使能，断开等状态下）*/
    u8  adv_type: 4;	/*广播类型，包含：无定向可连接广播，无定向不可连接广播，定向广播等*/
    u8  adv_channel;	/*广播使用的通道，bit0~2对应 channel 37~38*/
    u8  direct_address_info[7]; /*定向广播使用主机的地址信息,addr_type + address*/
    u8  set_local_addr_tag;     /*= USE_SET_LOCAL_ADDRESS_TAG,指定使用当前local_address_info,可以用于开多机指定设备地址*/
    u8  local_address_info[7];  /*可以指定设备地址开广播,addr_type + address*/
} adv_cfg_t;

static adv_cfg_t  fmy_server_adv_config;
static uint8_t    fmy_adv_data[ADV_RSP_PACKET_MAX];//max is 31
static uint8_t    fmy_scan_rsp_data[ADV_RSP_PACKET_MAX];//max is 31

#define FMY_FMNA_SOFTOFF_TIMER_MS    (180*1000) //非广播,非绑定模式,定时180s关机
static u16 softoff_timer_id;

#if FMY_DEBUG_TEST_MOTION_DETETION//for test
static uint16_t motion_test_id;
static bool motion_test_flag = 1;
#endif

//增加一个flash配置区用于记录绑定和更新token,防止token丢失,
//已存有token，升级时不要擦除,如要替换直接写入新的token信息即可
//配置区在xxx_build_cfg.h定义
static const char fmy_user_config_path[] = "mnt/sdfile/EXT_RESERVED/FINDMY";//配置区路径(isd_config_rule.c)
//***********************************************************************************************
extern int fmy_set_adv_enable(u8 enable);
static int fmy_set_adv_mode(uint8_t mode);
static int fmy_get_static_mac(uint8_t *mac);
static int fmy_set_static_mac(uint8_t *mac);
static int fmy_get_battery_level(void);
static int fmy_disconnect(uint16_t conn_handle, uint8_t reason);
static void fmy_test_get_send_sensor_data(void *priv);
extern void update_list_local_addr(u8 *old_local_addr, u8 *new_local_addr);

//***********************************************************************************************
static const fmna_att_handle_t fmna_att_handle_table = {
    .pairing_control_point_handle = ATT_CHARACTERISTIC_4F860001_943B_49EF_BED4_2F730304427A_01_VALUE_HANDLE,
    .owner_cfg_control_point_handle = ATT_CHARACTERISTIC_4F860002_943B_49EF_BED4_2F730304427A_01_VALUE_HANDLE,
    .owner_info_porint_handle = ATT_CHARACTERISTIC_4F860004_943B_49EF_BED4_2F730304427A_01_VALUE_HANDLE,
    .non_owner_control_point_handle = ATT_CHARACTERISTIC_4F860003_943B_49EF_BED4_2F730304427A_01_VALUE_HANDLE,
    .debug_control_point_handle = ATT_CHARACTERISTIC_4F860005_943B_49EF_BED4_2F730304427A_01_VALUE_HANDLE,
    .firmware_update_handle = ATT_CHARACTERISTIC_94110001_6D9B_4225_A4F1_6A4A7F01B0DE_01_VALUE_HANDLE,
};

/*************************************************************************************************/
/*!
 *  \brief     set+verify key rotations认证测试
 *
 *  \param      [in]time
 *
 *  \return     time
 *
 *  \note      用于配置key rotations的生成时间, 默认配置4s.
 */
/*************************************************************************************************/
uint32_t set_verify_key_rotations_time(uint32_t time)
{
    uint32_t timeout;
#if FMY_FMCA_TEST_MODE
    timeout = 4000; //4000ms
#else
    timeout = time;
#endif
    log_info("timeout %u ms", timeout);
    return timeout;
}

//============================================================================================
static void port_io_init(uint32_t port_io, uint32_t dir)
{
    gpio_hw_set_die(IO_PORT_SPILT(port_io), 1);
    gpio_hw_set_pull_down(IO_PORT_SPILT(port_io), 0);
    gpio_hw_set_pull_up(IO_PORT_SPILT(port_io), 0);
    gpio_hw_set_direction(IO_PORT_SPILT(port_io), dir);
}

/*************************************************************************************************/
static int fmy_set_clock_high_en(uint8_t enable)
{
    log_info("%s,%d", __FUNCTION__, enable);

    int sys_hz;
    if (sleep_overlay_get_owner() == OVERLAY_OWNER_TYPE_PMU) {
        if (enable) {
            sys_hz = TCFG_CLOCK_SYS_HZ_HIGH;
        } else {
            sys_hz = TCFG_CLOCK_SYS_HZ;
        }
        log_info("set sys_clock: %d HZ", sys_hz);
        clk_set("sys", sys_hz);
    } else {
        log_info("set sys_clock fail, overlay limit!!!");
    }
    return 0;
}
/*************************************************************************************************/
/*!
 *  \brief     overlay code+ram init
 *
 *  \param      [in]
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
static int fmy_fmna_overlay_ctrl(uint8_t enable, fmna_overlay_bit_type_t bit_type)
{
    if (enable) {
        if (!__fydata->overlay_bit_map) {
            sleep_run_check_enalbe(0, SLEEP_EN_TYPE_FMNA);
            sleep_overlay_set_destroy(OVERLAY_OWNER_TYPE_FMNA);
            // copy data数据
            if ((u32)&fmna_overlay_size) {
                memcpy(&fmna_overlay_addr, &fmna_overlay_begin, (u32)&fmna_overlay_size);
            }
            // clr bss
            if ((u32)&fmna_overlay_bss_size) {
                memset(&fmna_overlay_bss_addr, 0, (u32)&fmna_overlay_bss_size);
            }
        }

        if (__fydata->overlay_bit_map & (1 << bit_type)) {
            //overlay未释放重复被使用,需要查原因
            ASSERT(0, "overlay repeat used!!!");
        }
        __fydata->overlay_bit_map |= (1 << bit_type);

    } else {
        if (__fydata->overlay_bit_map & (1 << bit_type)) {
            __fydata->overlay_bit_map &= ~(1 << bit_type);
            if (!__fydata->overlay_bit_map) {
                //释放
                sleep_run_check_enalbe(1, SLEEP_EN_TYPE_FMNA);
                sleep_overlay_owner_release(OVERLAY_OWNER_TYPE_FMNA);
            }
        }
    }
    log_info("overlay_bit:%02x", __fydata->overlay_bit_map);
    return 0;
}


/*************************************************************************************************/
/*!
 *  \brief      reset system
 *
 *  \param      [in] delay_ticks
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
void fmy_systerm_reset(uint32_t delay_ticks)
{
    if (delay_ticks) {
        log_info("delay_reset: %u ticks", delay_ticks);
        os_time_dly(delay_ticks);
    }

    log_info("reset start......");
    cpu_reset();
    while (1);
}

/*************************************************************************************************/
/*!
 *  \brief      推送消息到app_core 任务，app处理
 *
 *  \param      [in]
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
static int fmy_event_post_msg(uint8_t priv_event, void *evt_data, uint32_t value, void *handler)
{
    struct sys_event *e = event_pool_alloc();
    e->type = SYS_FMNA_EVENT;
    e->u.fmna.event = priv_event;
    e->u.fmna.value = value;
    e->u.fmna.event_data = evt_data;
    e->u.fmna.handler = handler;
//    log_info("fmna_app_evnet_post: event=%d,evt_data= %x,value=%02x,handler= %08x,", priv_event, evt_data, value, handler);
    main_application_operation_event(NULL, e);
    return 0;
}

/*************************************************************************************************/
/*!
 *  \brief      提供接口reset static 地址
 *
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
static int fmy_reset_static_mac(uint8_t *mac)
{
    log_info("%s(%d)", __FUNCTION__, __LINE__);
    log_info("make new address");
    mac[0] = rand32() | STATIC_ADV_ADDR_TYPE_MASK;
    mac[1] = rand32();
    mac[2] = rand32();
    mac[3] = rand32();
    mac[4] = rand32();
    mac[5] = rand32();
    log_info_hexdump(mac, 6);

#if FMY_MAC_CHANGE_LOCK
    syscfg_write(CFG_FMNA_BLE_ADDRESS_INFO, mac, 6);
#endif

    return 0;
}

/*************************************************************************************************/
/*!
 *  \brief      提供接口获取static 地址
 *
 *  \param      [in]mac,--static address
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
static int fmy_get_static_mac(uint8_t *mac)
{
    u8 cur_ble_address[6];//high->low
    log_info("%s(%d)", __FUNCTION__, __LINE__);

#if FMY_MAC_CHANGE_LOCK
    if (!__fydata->make_new_mac_flag) {
        int ret = syscfg_read(CFG_FMNA_BLE_ADDRESS_INFO, cur_ble_address, 6);
        if (ret == 6) {
            log_info("get vm address");
            memcpy(mac, cur_ble_address, 6);
            log_info_hexdump(mac, 6);
            return 0;
        }
    } else {
        __fydata->make_new_mac_flag = 0;
    }
#endif

    log_info("make new address");
    log_info("=============make rand address");
    cur_ble_address[0] = rand32() | STATIC_ADV_ADDR_TYPE_MASK;
    cur_ble_address[1] = rand32();
    cur_ble_address[2] = rand32();
    cur_ble_address[3] = rand32();
    cur_ble_address[4] = rand32();
    cur_ble_address[5] = rand32();
    memcpy(mac, cur_ble_address, 6);
    log_info_hexdump(mac, 6);
#if FMY_MAC_CHANGE_LOCK
    log_info("update vm ble address1");
    syscfg_write(CFG_FMNA_BLE_ADDRESS_INFO, cur_ble_address, 6);
#endif
    return 0;
}

/*************************************************************************************************/
/*!
 *  \brief      提供接口配置static 地址
 *
 *  \param      [in]mac,--static address
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
static int fmy_set_static_mac(uint8_t *mac)
{
    log_info("%s(%d)", __FUNCTION__, __LINE__);
    const u8 empty_mac_addr[6] = {0, 0, 0, 0, 0, 0};
    uint8_t new_swap_addr[6];
    uint8_t old_swap_addr[6] = {0, 0, 0, 0, 0, 0};
    ble_set_make_random_address(1);
    swapX(mac, new_swap_addr, 6);

    void *app_ble_hdl = fmy_ble_hdl;
    if (app_ble_get_hdl_con_handle(fmy_ble_hdl) != 0) {
        log_info("======second dev adv_enable===");
        app_ble_hdl = fmy_second_ble_hdl;
    }

    //le_controller_set_random_mac(new_swap_addr);
    u8 *old_addr = app_ble_adv_addr_get(app_ble_hdl);
    if (old_addr) {
        swapX(old_addr, old_swap_addr, 6);
    }
    if (memcmp(mac, old_swap_addr, 6) && memcmp(old_swap_addr, empty_mac_addr, 6)) {
        update_list_local_addr(old_swap_addr, mac);
    }
    app_ble_set_mac_addr(fmy_ble_hdl, new_swap_addr);
    app_ble_set_mac_addr(fmy_second_ble_hdl, new_swap_addr);

#if FMY_PRODUCT_TEST_MODE
    fmy_product_test_add_dev_mac(new_swap_addr, 6);
#endif

    log_info_hexdump(new_swap_addr, 6);
    return 0;
}

/*************************************************************************************************/
/*!
 *  \brief      提供接口获取电量
 *
 *  \param      [in]
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
static int fmy_get_battery_level(void)
{
    fmy_update_battery_level();
    log_info("%s,bat_lev= %d", __FUNCTION__, __fydata->battery_level);
    return __fydata->battery_level;
}

/*************************************************************************************************/
/*!
 *  \brief      提供接口断开链路
 *
 *  \param      [in]conn_handle,reason
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
static int fmy_disconnect(uint16_t conn_handle, uint8_t reason)
{
#if FMY_PRODUCT_TEST_MODE
    if (fmy_product_test_begin()) {
        log_info("findmy product test not disconn");
        return 0;
    }
#endif

    log_info("%s(%d): %04x,%02x", __FUNCTION__, __LINE__, conn_handle, reason);

    if (app_ble_get_hdl_con_handle(fmy_ble_hdl) == conn_handle) {
        return app_ble_disconnect(fmy_ble_hdl);
    }

    if (app_ble_get_hdl_con_handle(fmy_second_ble_hdl) == conn_handle) {
        return app_ble_disconnect(fmy_second_ble_hdl);
    }
    return -1;
    // return ble_comm_disconnect_extend(conn_handle, reason);

}

#if (SOUND_PASSIVE_BUZZER == GPTIMER_PWM_MODE)
// 无源蜂鸣器需要交流信号去驱动，用gptimer-pwm来推信号
#include "gptimer.h"
static u32 gptimer_pwm_id = 0;
static void fmy_sound_passive_buzzer_init(void)
{
    if (gptimer_pwm_id == 0) {
        const struct gptimer_config pwm_config = {
            .pwm.freq = DEV_SOUND_GPTIM_PWM_FREQ, //设置输出频率
            .pwm.duty = DEV_SOUND_GPTIM_PWM_DUTY, //设置占空比
            .pwm.port = ((u32)(SOUND_GPIO_PORT)) / 16, //设置pwm输出IO_ PORTA_02
            .pwm.pin = BIT(((u32)(SOUND_GPIO_PORT)) % 16), //设置pwm输出IO_PORTA_02
            .mode = GPTIMER_MODE_PWM, //设置工作模式
        };
        gptimer_pwm_id = gptimer_init(TIMER1, &pwm_config);
        log_info("gptimer pwm init id: 0x%x", gptimer_pwm_id);
    }
}

static void fmy_sound_passive_buzzer_deinit(void)
{
    if (gptimer_pwm_id) {
        gptimer_deinit(gptimer_pwm_id);
        log_info("gptimer pwm deinit id: 0x%x", gptimer_pwm_id);
        gptimer_pwm_id = 0;
    }
}

/*************************************************************************************************/
/*!
 *  \brief     提供开关sound
 *
 *  \param      [in] pwm_ch, on_off: 1 or 0
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
static void fmy_sound_passive_onoff(bool on_off)
{
    // 开关低功耗，pwm模块会在低功耗时被关闭
    fmy_state_idle_set_active(on_off);
    // 开、关pwm输出
    if (on_off) {
        gpio_set_mode(IO_PORT_SPILT(SOUND_GPIO_PORT), PORT_OUTPUT_LOW); //IO口设为输出
        gptimer_set_pwm_freq(gptimer_pwm_id, DEV_SOUND_GPTIM_PWM_FREQ);
        gptimer_set_pwm_duty(gptimer_pwm_id, DEV_SOUND_GPTIM_PWM_DUTY); //设置pwm占空比
        gptimer_start(gptimer_pwm_id); //启动timer
        gptimer_pwm_flip(gptimer_pwm_id); //pwm翻转
        log_info("gptimer pwm on");
    } else {
        gpio_set_mode(IO_PORT_SPILT(SOUND_GPIO_PORT), PORT_HIGHZ); //IO口设为高阻
        gptimer_pause(gptimer_pwm_id);
        log_info("gptimer pwm off");
    }
}
#endif

#if (SOUND_PASSIVE_BUZZER == LED_PWM_MODE)
// 无源蜂鸣器需要交流信号去驱动，用pwm_led来推信号,低功耗模式下可用
#include "led_api.h"
#include "pwm_led.h"
static void fmy_sound_passive_buzzer_init(void)
{
    const led_board_cfg_t buzzer_cfg = {
        .layout = ONE_IO_ONE_LED,
        .led0.port = SOUND_GPIO_PORT,  //设置输出io
        .led0.logic = BRIGHT_BY_HIGH,
        .led0.brightness = DEV_SOUND_PWM_DUTY,  //设置占空比
    };
    led_effect_board_init(&buzzer_cfg);
    log_info("buzzer init ");

}

static void fmy_sound_passive_buzzer_deinit(void)
{
    pwm_led_hw_close();
    log_info("buzzer deinit ");

}
/*************************************************************************************************/
/*!
 *  \brief     提供开关sound
 *
 *  \param      [in] pwm_ch, on_off: 1 or 0
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
static void fmy_sound_passive_onoff(bool on_off)
{

    LED_PLATFORM_DATA_BEGIN(sound_data)
    .ctl_option = CTL_LED0_ONLY,
     .ctl_mode = CYCLE_ONCE_BRIGHT,
      .ctl_cycle = 20,//*50 =1000
       .ctl_cycle_num = 0,
        .once_bright.bright_time = 10,//*50=500
                     LED_PLATFORM_DATA_END()
                     // 开、关pwm输出
    if (on_off) {
        led_effect_output(&sound_data);
        log_info("pwm on");
    } else {
        pwm_led_hw_close();
        log_info("pwm off");
    }
}
#endif

/*************************************************************************************************/
/*!
 *  \brief      定时处理蜂鸣器切换开关状态
 *
 *  \param      [in]
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
static void fmy_sound_timer_control(void *priv)
{
    FMY_DEV_SOUND_STATE(__fydata->sound_onoff);
    __fydata->sound_onoff = !__fydata->sound_onoff;
}

/*************************************************************************************************/
/*!
 *  \brief      提供蜂鸣器开关操作操作处理
 *
 *  \param      [in] op
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
static int fmy_sound_control(FMNA_SOUND_OP_t op)
{
    log_info("func:%s,op= %d", __FUNCTION__, op);
    switch (op) {
    case FMNA_SOUND_INIT:
        FMY_DEV_SOUND_INIT();
        FMY_DEV_SOUND_STATE(PORT_VALUE_LOW);
        break;

    case FMNA_SOUND_START:
#if TCFG_PWMLED_ENABLE
        fmy_state_idle_set_active(true);
#endif
        __fydata->sound_onoff = 1;
        if (!__fydata->sound_ctrl_timer_id) {
            __fydata->sound_ctrl_timer_id = sys_timer_add(NULL, fmy_sound_timer_control, SOUND_TICKS_MS);
        }
        break;

    case FMNA_SOUND_STOP:
#if TCFG_PWMLED_ENABLE
        fmy_state_idle_set_active(false);
#endif

        if (__fydata->sound_ctrl_timer_id) {
            sys_timer_del(__fydata->sound_ctrl_timer_id);
            __fydata->sound_ctrl_timer_id = 0;
        }
        FMY_DEV_SOUND_STATE(PORT_VALUE_LOW);
        break;

    default:
        break;
    }

    return 1;
}

/*************************************************************************************************/
/*!
 *  \brief      提供蜂鸣器响的场景
 *
 *  \param      [in] cnt_on ---响的次数
 *  \param      [in] cnt_10ms ---响的持续时间
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
static void fmy_sound_set_effect(u8 cnt_on, u8 cnt_10ms)
{
    log_info("%s,%d,%d", __FUNCTION__, cnt_on, cnt_10ms);
#ifdef SOUND_GPIO_PORT
    for (u8 i = 0; i < cnt_on; i++) {
        FMY_DEV_SOUND_STATE(PORT_VALUE_HIGH);
        os_time_dly(cnt_10ms);
        FMY_DEV_SOUND_STATE(PORT_VALUE_LOW);
        os_time_dly(cnt_10ms);
    }
#endif
}

/*************************************************************************************************/
/*!
 *  \brief      设置关机操作
 **  \param      [in] priv: =0,check is paired
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
static void fmy_fmna_set_softoff(int priv)
{
    log_info("%s,%d", __FUNCTION__, priv);

    if (priv == 0 && fmna_connection_is_fmna_paired()) {
        log_info("paired not to softoff");
        return;
    }

    set_key_driver_scan_enable(0);
    ble_module_enable(0);
    fmy_sound_set_effect(3, 20);
    dev_post_event_to_user(POWER_EVENT_POWER_SOFTOFF, 0);
}

/*************************************************************************************************/
/*!
 *  \brief      设置是否执行定时关机操作
 *
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
void fmy_fmna_timer_softoff_enable(u8 enable)
{
    if (fmna_connection_is_fmna_paired()) {
        //绑定状态不允许关机
        return;
    }

    log_info("%s,%d", __FUNCTION__, enable);

    if (softoff_timer_id) {
        sys_timeout_del(softoff_timer_id);
        softoff_timer_id = 0;
    }

    if (enable) {
        //reset
        softoff_timer_id = sys_timeout_add((void *)0, (void *)fmy_fmna_set_softoff, FMY_FMNA_SOFTOFF_TIMER_MS);
    }
}


/*************************************************************************************************/
/*!
 *  \brief      配对超时处理
 *
 *  \param      [in] priv --no used
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
static void fmy_pairing_timeout_handle(void *priv)
{
    __fydata->pairing_mode_timer_id = 0;
    __fydata->pairing_mode_enable = 0;
    if (__fydata->adv_fmna_state == FMNA_SM_PAIR) {
        log_info("%s,%d", __FUNCTION__, __LINE__);
        fmy_set_adv_enable(0);
        fmy_set_clock_high_en(0);
        fmy_fmna_set_softoff(0); //配对超时后软关机
    }
}

/*************************************************************************************************/
/*!
 *  \brief      配对超时定时器停止
 *
 *  \param      [in]
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
void fmy_pairing_timeout_stop(void)
{
    if (__fydata->pairing_mode_timer_id) {
        log_info("%s,%d", __FUNCTION__, __LINE__);
        sys_timeout_del(__fydata->pairing_mode_timer_id);
        __fydata->pairing_mode_timer_id = 0;
    }
}

/*************************************************************************************************/
/*!
 *  \brief      配对超时定时器开始
 *
 *  \param      [in]
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
void fmy_pairing_timeout_start(void)
{
    log_info("%s,%d", __FUNCTION__, __LINE__);
    if (__fydata->pairing_mode_timer_id) {
        fmy_pairing_timeout_stop();
    }
    fmy_set_clock_high_en(1);
    __fydata->pairing_mode_timer_id = sys_timeout_add(0, fmy_pairing_timeout_handle, FMY_ADV_PAIR_TIMEOUT_MS);
    fmy_fmna_timer_softoff_enable(0);
}

/*************************************************************************************************/
/*!
 *  \brief      提供reset 广播adv操作
 *
 *  \param      [in]
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
static void fmy_pairing_restart_adv(void)
{
    if (__fydata->adv_fmna_state == FMNA_SM_PAIR && BLE_ST_ADV != fmy_ble_state) {
        log_info("%s,%d", __FUNCTION__, __LINE__);
        __fydata->pairing_mode_enable = 1;
        fmy_set_adv_enable(1);
        fmy_pairing_timeout_start();
    }
}

/*************************************************************************************************/
/*!
 *  \brief      提供reset配置地址操作
 *
 *  \param      [in]
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
void fmy_pairing_reset_address(void)
{
    u8 address[6];
    ble_state_e cur_state;
    if (fmy_ble_state == BLE_ST_ADV) {
        log_info("%s,%d", __FUNCTION__, __LINE__);
        cur_state = fmy_ble_state;
        fmy_set_adv_enable(0);
        __fydata->make_new_mac_flag = 1;
        fmy_get_static_mac(address);
        fmy_set_static_mac(address);
        if (BLE_ST_ADV == cur_state) {
            fmy_set_adv_enable(1);
        }
    }
}

/*************************************************************************************************/
/*!
 *  \brief      组织adv包数据，放入buff
 *
 *  \param      [in] fmna_state,fmna_payload,size
 *
 *  \return     0
 *
 *  \note
 */
/*************************************************************************************************/
static int fmy_set_adv_data(uint8_t fmna_state, uint8_t *fmna_payload, uint8_t size)
{
    uint8_t cnt = 0;
    uint8_t *buf = fmy_adv_data;

    switch (fmna_state) {
    case FMNA_SM_PAIR:
        buf[cnt++] = 3;
        buf[cnt++] = 3;
        buf[cnt++] = FMY_UUID_SERVICE & 0xff;
        buf[cnt++] = (FMY_UUID_SERVICE >> 8);
        buf[cnt++] = 3 + size;//3 + size -1;
        buf[cnt++] = 0x16;
        buf[cnt++] = FMY_UUID_SERVICE & 0xff;
        buf[cnt++] = (FMY_UUID_SERVICE >> 8);
        break;

    case FMNA_SM_NEARBY:
        buf[cnt++] = 7;
        buf[cnt++] = 0xff;
        buf[cnt++] = APPLE_VENDOR_ID & 0xff;
        buf[cnt++] = (APPLE_VENDOR_ID >> 8);
        break;

    case FMNA_SM_SEPARATED:
        buf[cnt++] = 0x1E;
        buf[cnt++] = 0xff;
        buf[cnt++] = APPLE_VENDOR_ID & 0xff;
        buf[cnt++] = (APPLE_VENDOR_ID >> 8);
        break;

    default:
        log_info("err_state: fmna_state= %d", fmna_state);
        break;

    }

    __fydata->adv_fmna_state = fmna_state;
    memcpy(&buf[cnt], fmna_payload, size);
    cnt += size;
    tag_log("fmy state(%d), adv_data(%d)", fmna_state, cnt);
    log_info_hexdump(buf, cnt);

    fmy_server_adv_config.adv_data_len = cnt;
    fmy_server_adv_config.adv_data = fmy_adv_data;
    fmy_server_adv_config.rsp_data_len = 0;
    fmy_server_adv_config.rsp_data = fmy_scan_rsp_data;
    return 0;
}

/*************************************************************************************************/
/*!
 *  \brief      配置广播参数
 *
 *  \param      [in] mode
 *
 *  \return
 *
 *  \note      开广播前配置都有效
 */
/*************************************************************************************************/
static int fmy_set_adv_mode(uint8_t mode)
{
    if (mode > FMNA_ADV_MODE_SLOW) {
        return -1;
    }

    fmy_server_adv_config.adv_auto_do = 0;
    fmy_server_adv_config.adv_type = ADV_IND;
    fmy_server_adv_config.adv_channel = ADV_CHANNEL_ALL;

    switch (__fydata->adv_fmna_state) {
    case FMNA_SM_PAIR:
        tag_log("FMNA_SM_PAIR");
        fmy_server_adv_config.adv_interval = fmna_pairing_adv_interval[mode];
        break;
    case FMNA_SM_SEPARATED:
        tag_log("FMNA_SM_SEPARATED");
        fmy_server_adv_config.adv_interval = fmna_separated_adv_interval[mode];
        break;
    case FMNA_SM_NEARBY:
        tag_log("FMNA_SM_NEARBY");
        fmy_server_adv_config.adv_interval = fmna_nearby_adv_interval[mode];
        if (app_ble_get_hdl_con_handle(fmy_ble_hdl) != 0) {
            tag_log("===set_adv second devices===");
            fmy_server_adv_config.adv_interval = FMY_FMNA_NEARBY_ADV_SLOW_INTERVAL;
        } else {
        }
    default:
        break;

    }

    tag_log("set_adv_mode(%d), adv_fmna_state(%d), adv_interval= %04x, adv_type= %d", mode, __fydata->adv_fmna_state, fmy_server_adv_config.adv_interval, fmy_server_adv_config.adv_type);
    return 0;
}

/*************************************************************************************************/
/*!
 *  \brief     开启广播使能
 *
 *  \param      [in] enable
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
extern u8 fmna_dont_adv;
int fmy_set_adv_enable(u8 enable)
{
    log_info("%s(%d): %d", __FUNCTION__, __LINE__, enable);

    void *app_ble_hdl = fmy_ble_hdl;
    if (app_ble_adv_state_get(fmy_second_ble_hdl)) {
        log_info("======second dev adv_disable===");
        app_ble_hdl = fmy_second_ble_hdl;
    } else if (app_ble_get_hdl_con_handle(fmy_ble_hdl) != 0) {
        log_info("======second dev adv_enable===");
        app_ble_hdl = fmy_second_ble_hdl;
    }

    if (enable) {
        if (fmna_dont_adv) {
            log_info("adv fail, low battery state, stop advertising");
            return 0;
        }

        if (!__fy_vm->is_open) {
            log_info("fmy is not open, adv is locked!");
            return 0;
        }
        if (__fydata->adv_fmna_state == FMNA_SM_PAIR) {
            /* if (0 == __fydata->pairing_mode_enable) { */
            /* log_info("hold Find My network pairing mode!!!"); */
            /* return 0; */
            /* } else { */
            if (__fydata->pairing_mode_timer_id) {
                log_info("reset pairing timer");
                fmy_pairing_timeout_stop();
                fmy_pairing_timeout_start();
            } else {
                log_info("start pairing timer");
                fmy_pairing_timeout_start();
            }
            /* } */
        } else {
            //other state,bonded, default pairing unlock
            __fydata->pairing_mode_enable = 1;
        }

        /* if (ble_comm_dev_get_connected_nums(GATT_ROLE_SERVER)) { */
        /* log_info("======second dev adv_enable==="); */
        /* } */

        /* ble_gatt_server_set_adv_config(&fmy_server_adv_config); */
        // if (app_ble_get_hdl_con_handle(app_ble_hdl) == 0) {
        app_ble_set_adv_param(app_ble_hdl, \
                              fmy_server_adv_config.adv_interval, \
                              fmy_server_adv_config.adv_type, \
                              fmy_server_adv_config.adv_channel);
        app_ble_adv_data_set(app_ble_hdl, \
                             (u8 *)fmy_server_adv_config.adv_data,
                             fmy_server_adv_config.adv_data_len);
        app_ble_rsp_data_set(app_ble_hdl, \
                             (u8 *)fmy_server_adv_config.rsp_data,
                             fmy_server_adv_config.rsp_data_len);
        // }
    }

    if (enable && BLE_ST_ADV == fmy_ble_state) {
        log_info("already adv open!!!");
        return 0;
    }

    /* ble_gatt_server_adv_enable(enable); */
    if (enable) {
        fmy_ble_state = BLE_ST_ADV;
    } else {
        fmy_ble_state = BLE_ST_IDLE;
    }

    log_info(">>>> fmy fmy adv:%x %x", (u32)app_ble_hdl, app_ble_get_hdl_con_handle(app_ble_hdl));
    //if (enable) {
    //   if (app_ble_get_hdl_con_handle(app_ble_hdl) == 0) {
    //        app_ble_adv_enable(app_ble_hdl, enable);
    //    }
    //} else {
    app_ble_adv_enable(app_ble_hdl, enable);
    //}
    log_info("%s(%d): %d", __FUNCTION__, __LINE__, enable);
    return 0;
}

/*************************************************************************************************/
/*!
 *  \brief      提供att发送数据接口
 *
 *  \param      [in]conn_handle,att_handle,data,len,op_type
 *
 *  \return     0-success,非0-fail
 *
 *  \note
 */
/*************************************************************************************************/
int ble_fmy_att_send_data(u16 conn_handle, u16 att_handle, u8 *data, u16 len, att_op_type_e op_type)
{
    log_info("att_send:con_hdl= %04x,att_hdl= %04x,le= %d,op_type= %d", conn_handle, att_handle, len, op_type);
    log_info_hexdump(data, len > 32 ? 32 : len);

    if (app_ble_get_hdl_con_handle(fmy_ble_hdl) == conn_handle) {
        return app_ble_att_send_data(fmy_ble_hdl, att_handle, data, len, op_type);
    }

    if (app_ble_get_hdl_con_handle(fmy_second_ble_hdl) == conn_handle) {
        return app_ble_att_send_data(fmy_second_ble_hdl, att_handle, data, len, op_type);
    }

    return -1;
}

/*************************************************************************************************/
/*!
 *  \brief      断开连接
 *
 *  \param      [in]
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
void fmy_test_disconnect(void)
{
    log_info("%s", __FUNCTION__);
    fmna_connection_disconnect_all();
}

/*************************************************************************************************/
/*!
 *  \brief      认证测试电量变化接口
 *
 *  \param      [in] bat_val--fmna_bat_state_level_t
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
static void fmy_test_switch_battery_level(uint8_t bat_val)
{
    __fydata->battery_level = bat_val;
    log_info("%s, bat= %d", __FUNCTION__, __fydata->battery_level);
}

/*************************************************************************************************/
/*!
 *  \brief      state callback，状态类别参考FMNA_SM_State_t枚举体
 *
 *  \param      [in]fmy_state, state_string
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
static uint16_t fmy_state_callback(FMNA_SM_State_t fmy_state, const char *state_string)
{
    log_info("fmy state change->fmy_state:%s", state_string);
    switch (fmy_state) {
    case FMNA_SM_FMNA_PAIR_COMPLETE:
        log_info(">>>findmy pair success!!");
        fmy_pairing_timeout_stop();
        fmy_set_clock_high_en(0);
#if (CONFIG_APP_FMY_FHN_DUAL)
        u8 protocol_init_state = 0x01; //APPLE_FMY_PAIRED_DONE
        syscfg_write(CFG_LAST_SW_APP_ID, (uint8_t *)&protocol_init_state, sizeof(protocol_init_state));
#endif
        break;
    case FMNA_SM_UNPAIR:
        log_info(">>>findmy unpair success!!");
        fmy_pairing_timeout_stop();
        __fydata->pairing_mode_enable = 0;
        fmy_fmna_timer_softoff_enable(1);
#if (CONFIG_APP_FMY_FHN_DUAL)
        protocol_init_state = 0x00; //APP_NO_PAIRED_STATE
        syscfg_write(CFG_LAST_SW_APP_ID, (uint8_t *)&protocol_init_state, sizeof(protocol_init_state));
        fmy_fmna_set_softoff(1);
#endif
        break;
    default:
        break;
    }
    return 0;
}

/*************************************************************************************************/
/*!
 *  \brief      事件定时器处理
 *
 *  \param      [in]
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
#define UI_LED_ON_STATE        1
#define UI_LED_OFF_STATE       0
static void fmy_event_timer_handle(void *priv)
{
#ifdef LED_PAIR_GAPIO_POR

    static uint8_t cnt = 0;
    putchar('^');
    if (cnt++ % 15 == 0) {
        //    see memory's status
        /* mem_stats(); */
    }

    static uint8_t led_state = UI_LED_OFF_STATE; //

    //ADV 指示灯状态
    if (fmy_ble_state == BLE_ST_ADV) {
        putchar('0' + __fydata->adv_fmna_state);
        switch (__fydata->adv_fmna_state) {
        case FMNA_SM_PAIR:
            if (__fydata->pairing_mode_enable) {
                led_state = !led_state;
            } else {
                //hold pair adv
                led_state = UI_LED_OFF_STATE;
            }
            break;

        case FMNA_SM_NEARBY:
            if (cnt % 3 == 0) {
                led_state = UI_LED_ON_STATE;
            } else {
                led_state = UI_LED_OFF_STATE;
            }
            break;

        case FMNA_SM_SEPARATED:
            if (cnt % 7 == 0) {
                led_state = UI_LED_ON_STATE;
            } else {
                led_state = UI_LED_OFF_STATE;
            }
            break;

        default:
            led_state = UI_LED_OFF_STATE;
            break;

        }
    } else {
        led_state = UI_LED_OFF_STATE;
    }

    if (led_state) {
        DEV_OPEN_LED_STATE();
    } else {
        DEV_CLOSE_LED_STATE();
    }

#endif

}

/*************************************************************************************************/
/*!
 *  \brief      定义fmna库调用接口，给库调用
 *
 *  \param      [in]
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
const fmna_app_api_t fmna_app_api_table = {
    .evnet_post_msg = fmy_event_post_msg,
    .set_adv_data = fmy_set_adv_data,
    .set_adv_mode = fmy_set_adv_mode,
    .set_adv_enable = fmy_set_adv_enable,
    .get_mac = fmy_get_static_mac,
    .set_mac = fmy_set_static_mac,
    .att_send_data = ble_fmy_att_send_data,
    .get_battery_level = fmy_get_battery_level,
    .call_disconnect = fmy_disconnect,
    .sound_control = fmy_sound_control,

#if TCFG_GSENSOR_ENABLE
    .sensor_init = sensor_init,
    .sensor_deinit = sensor_deinit,
    .motion_deteted = sensor_motion_detection,
#endif

#if FMY_OTA_SUPPORT_CONFIG
    .uarp_ota_process = fmy_ota_process,
#else
    .uarp_ota_process = NULL,
#endif

    .state_callback = fmy_state_callback,
    .check_capability = fmy_check_capabilities_is_enalbe,
    .overlay_ctrl = fmy_fmna_overlay_ctrl,
    .set_clock_high_enable = fmy_set_clock_high_en,
};

/*************************************************************************************************/
/*!
 *  \brief      获取配置去最后的用户信息
 *
 *  \param      [in]
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
static bool fmy_read_last_user_config(void)
{
    bool result = false;
    uint8_t *ram_buf = my_zalloc(16 + 16 + 1024);
    fmna_input_cfg_t ouput_cfg;
    log_info("=>read user_cfg info");
    if (ram_buf) {
        ouput_cfg.serial_number = &ram_buf[0];
        ouput_cfg.uuid = &ram_buf[16];
        ouput_cfg.token = &ram_buf[32];
        ret_code_t ret = fmna_user_cfg_read(&ouput_cfg);
        if (ret == FMY_SUCCESS) {
            log_info("serial_number:");
            log_hex_print(ouput_cfg.serial_number, 16);
            log_info("uuid:");
            log_hex_print(ouput_cfg.uuid, 16);
            log_info("token:");
            log_hex_print(ouput_cfg.token, 1024);
            result = true;
        } else {
            log_info("user_cfg is NULL,%d", ret);
        }
        my_free(ram_buf);
    } else {
        log_info("read malloc fail!");
    }
    return result;
}

/*************************************************************************************************/
/*!
 *  \brief      配置用户认证信息,product_data,uid,uuid,token
 *
 *  \param      [in]
 *
 *  \return
 *
 *  \note  token信息写入，慎重修改！！！！！！
 */
/*************************************************************************************************/
static int fmy_set_user_infomation(void)
{
    ret_code_t ret = FMY_SUCCESS;
    fmna_input_cfg_t input_cfg;

    //mem_stats(); //函数无定义, 待适配
    //设置配置区的路径,配置区在xxx_build_cfg.h定义
    //patch, product, crypto_enc_key,每次上电都要配置一下
    fmna_user_cfg_set_patch(fmy_user_config_path);
    fmna_set_product_data(fmy_product_data);
#if FMY_PRODUCT_TEST_MODE
    fmy_product_test_set_product_data(fmy_product_data);
#endif

    ret = fmna_set_crypto_enc_key_config(fmy_Server_Encryption_Key, fmy_Signature_Verification_Key);
    if (ret) {
        ASSERT(0, "set_crypto_enc_key_fail,%d", ret);
    }

    //!!!配置区写入有效的token,为空时默认写入一次，使用后token会被手机更新
    //注意不要重复写入,以免token被手机更新后,丢失失效
    uint8_t *data_ram = my_zalloc(16 + 1024);

    if (data_ram) {
        fmna_user_cfg_set_patch(fmy_user_config_path);
        ret = fmna_user_cfg_open();
        if (ret != FMY_SUCCESS) {
            log_info("open user_cfg fail,%d", ret);
            goto w_end_free;
        }


        //先检查配置区是否已存入token
        if (fmna_user_cfg_is_exist()) {
            //用户可确定保存的token是否有效，如果无效可修改流程，写入新的token替换
            //注意不要重复写入,以免token被手机更新后,丢失失效
            log_info("===exist fmy_cfg info!");
            my_free(data_ram);//先释放
            data_ram = 0;
            fmy_read_last_user_config();
            fmna_user_cfg_close();
            goto w_end_free;
        }

        //配置区存在,但token为空才写入
        input_cfg.serial_number = (void *)fmy_serial_number;
        input_cfg.uuid = data_ram;
        input_cfg.token = &data_ram[16];

#if UUID_TOKEN_IS_BASE64_MODE
        //base64格式转换
        int len = uuid_str_to_hex(fmy_token_uuid_char, input_cfg.uuid);
        if (len != 16) {
            log_info("err uuid char");
            ret = FMY_ERROR_INVALID_DATA;
        } else {
            len = fmna_Base64Decode((char *)(void *)fmy_token_auth_char, (char *)(void *)input_cfg.token, 1024);
            if (len == 0) {
                log_info("err token char");
                ret = FMY_ERROR_INVALID_DATA;
            }
        }
#else
        //hex格式copy
        memcpy(input_cfg.uuid, fmy_token_uuid_hex, 16);
        memcpy(input_cfg.token, fmy_token_auth_hex, sizeof(fmy_token_auth_hex));
#endif

        if (ret == FMY_SUCCESS) {
            //写入完需要判断返回值,确定是否成功
            ret = fmna_user_cfg_write(&input_cfg);
            if (ret == FMY_SUCCESS) {
                log_info("===update fmy_cfg success!");
                //read and display
                fmy_read_last_user_config();
            }
            fmna_user_cfg_close();
        }

w_end_free:
        if (data_ram) {
            my_free(data_ram);
        }
    } else {
        ret = FMY_ERROR_NO_MEM;
    }

    if (ret == FMY_SUCCESS) {
        log_info("set user_cfg succ");
    } else {
        log_info("set user_cfg fail,%d", ret);
    }

    return ret;
}

/*************************************************************************************************/
/*!
 *  \brief      设备初始化信息
 *
 *  \param      [in]
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
static void fmy_devices_init(void)
{
    log_info("%s", __FUNCTION__);

#ifdef LED_KEY_GAPIO_PORT
    port_io_init(LED_KEY_GAPIO_PORT, PORT_DIR_OUPUT);
    gpio_write(LED_KEY_GAPIO_PORT, PORT_VALUE_HIGH);
#endif

    FMY_DEV_SOUND_INIT();
    FMY_DEV_SOUND_STATE(PORT_VALUE_HIGH);

#ifdef LED_PAIR_GAPIO_POR
    port_io_init(LED_PAIR_GAPIO_POR, PORT_DIR_OUPUT);
    gpio_write(LED_PAIR_GAPIO_POR, PORT_VALUE_LOW);
#endif

    os_time_dly(100);

#ifdef LED_KEY_GAPIO_PORT
    gpio_write(LED_KEY_GAPIO_PORT, PORT_VALUE_LOW);
#endif

//    FMY_DEV_SOUND_STATE(PORT_VALUE_LOW);

#ifdef LED_PAIR_GAPIO_POR
    led_fmy_event_id = sys_timer_add(0, fmy_event_timer_handle, 1000);
#endif

}

/*************************************************************************************************/
/*!
 *  \brief      设备deinit
 *
 *  \param      [in]
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
static void fmy_devices_deinit(void)
{
    log_info("%s", __FUNCTION__);

#ifdef LED_KEY_GAPIO_PORT
    gpio_deinit(IO_PORT_SPILT(LED_KEY_GAPIO_PORT));
#endif

    FMY_DEV_SOUND_DEINIT();

#ifdef LED_PAIR_GAPIO_POR
    gpio_deinit(IO_PORT_SPILT(LED_PAIR_GAPIO_POR));
#endif

    os_time_dly(100);

#ifdef LED_KEY_GAPIO_PORT
    gpio_deinit(IO_PORT_SPILT(LED_KEY_GAPIO_PORT));
#endif

#if TCFG_GSENSOR_ENABLE
    sensor_deinit();
#endif
//    FMY_DEV_SOUND_STATE(PORT_VALUE_LOW);

#ifdef LED_PAIR_GAPIO_POR
    sys_timer_del(led_fmy_event_id);
#endif

}
void fmy_fmna_adv_cofig_init(void)
{
    fmy_server_adv_config.adv_auto_do = 0;
    //ble_gatt_server_set_adv_config(&fmy_server_adv_config);
}

/*************************************************************************************************/
/*!
 *  \brief      fmna模块初始化
 *
 *  \param      [in]
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
void fmy_fmna_init(void)
{
    log_info("fmna_init, uarp_en %d, %s,%s", FMY_OTA_SUPPORT_CONFIG, __DATE__, __TIME__);
    log_info("production mode= %d, fmy_version= %d", TOKEN_ID_PRODUCTION_MODE,
             FMY_FW_VERSION_MAJOR_NUMBER * 100 + FMY_FW_VERSION_MINOR_NUMBER * 10 + FMY_FW_VERSION_REVISION_NUMBER);
    //ble_rf_vendor_set_config(ble_rf_vendor_get_config() | BIT(2)); //函数无定义, 待适配
    fmy_devices_init();
    //用户信息配置
    fmy_set_user_infomation();
    //配置库可用VM id
    fmna_config_user_vm_rang(CFG_FMNA_SOFTWARE_AUTH_START, CFG_FMNA_SOFTWARE_AUTH_END);
    //配置库可用api
    fmna_set_app_api((void *)&fmna_app_api_table);
    //配置库可用att handle 表
    fmna_gatt_set_att_handle_table(&fmna_att_handle_table);
    //配置库的上报的 firmware version
    fmna_version_init(FMY_FW_VERSION_MAJOR_NUMBER, FMY_FW_VERSION_MINOR_NUMBER, FMY_FW_VERSION_REVISION_NUMBER);
    //启动库初始化运行
    fmna_main_start();
    //配置无操作定时关机
    fmy_fmna_timer_softoff_enable(1);

    log_info("reboot fmna state: %d", fmna_get_current_state());
}

/*************************************************************************************************/
/*!
 *  \brief      fmna模块初始化
 *
 *  \param      [in]
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
void fmy_fmna_deinit(void)
{
    log_info("fmna_deinit, uarp_en %d, %s,%s", FMY_OTA_SUPPORT_CONFIG, __DATE__, __TIME__);
    log_info("production mode= %d, fmy_version= %d", TOKEN_ID_PRODUCTION_MODE,
             FMY_FW_VERSION_MAJOR_NUMBER * 100 + FMY_FW_VERSION_MINOR_NUMBER * 10 + FMY_FW_VERSION_REVISION_NUMBER);
    //ble_rf_vendor_set_config(ble_rf_vendor_get_config() | BIT(2)); //函数无定义, 待适配
    fmy_devices_deinit();
    //退出启动库
    fmna_main_exit();
    //配置无操作定时关机
    fmy_fmna_timer_softoff_enable(0);
    //关闭配对广播超时定时器
    fmy_pairing_timeout_stop();

    log_info("reboot fmna state: %d", fmna_get_current_state());
}

static void fmy_set_adv_enable_timeout(void *priv)
{
    fmy_set_adv_enable((u8)priv);
}

int fmy_enable(bool en)
{
    // 写开关标志位
    __fy_vm->is_open = en;
    fmy_vm_deal(__fy_vm, 1);

    if (en) {
        log_info(">>>>>fmy open");
        // 使能fmy外设
        //fmy_devices_init();
        // 处于配对状态就不需要做开关配对广播操作
        /* if (__fydata->adv_fmna_state == FMNA_SM_PAIR) { */
        /* log_info("err:fmna_state == FMNA_SM_PAIR\n"); */
        /* return 0; */
        /* } */
    } else {
        log_info(">>>>>fmy close");
        // 关闭findmy外设
        //fmy_devices_deinit();
        // 如果处于连接状态则需要先断开连接再关广播
        /*if (__fydata->fmna_state == FMNA_SM_CONNECTED) {
            fmy_test_disconnect();
            sys_timeout_add((void *)0, fmy_set_adv_enable_timeout, 500);
            return 0;
        }*/
    }
    // 开关广播操作
    return fmy_set_adv_enable(en);
}

// 开关配对广播
void fmy_open_close_pairing_mode(bool en)
{
    if (en) {
        log_info(">>>fmy start pairing adv");
        fmy_pairing_reset_address();
        fmy_pairing_restart_adv();
    } else {
        if (__fydata->adv_fmna_state == FMNA_SM_PAIR) {
            log_info(">>>fmy close pairing adv");
            __fydata->pairing_mode_enable = 0;
            fmy_set_adv_enable(0);
            fmy_pairing_timeout_stop();
        }
    }
}
// 是否配对, 1:已配对 0:未配对
bool fmy_get_pair_state(void)
{
    return fmna_connection_is_fmna_paired();
}

extern void fmna_factory_reset(void *priv);
// 手动强制解除配对
void fmy_factory_reset(void)
{
    log_info(">>>findmy factory reset!");
    fmy_sound_control(FMNA_SOUND_STOP);
    fmna_factory_reset(NULL);
}

void fmy_info_save_before_factory_reset(void)
{
    log_info(">>> fmy_info_save_before_factory_reset");
    __fy_vm->reset_config = 1;
    set_key_driver_scan_enable(0);
    fmy_vm_deal(__fy_vm, 1);
}

/*************************************************************************************************/
/*!
 *  \brief      led超时状态处理
 *
 *  \param      [in]
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/

static void fmy_led_timeout_handle(uint32_t priv)
{
#ifdef LED_KEY_GAPIO_PORT
    gpio_write(LED_KEY_GAPIO_PORT, PORT_VALUE_LOW);
#endif
}

#if FMY_DEBUG_TEST_MOTION_DETETION
//测试sensor数据获取
static void fmy_test_get_send_sensor_data(void *priv)
{

#if FMY_DEBUG_SENSOR_TO_UART_ENBALE
    log_info("sensor to uart");
    sensor_uart_send_data();
#else
    if (sensor_motion_detection()) {
        log_info("sensor is moving!!");
    } else {
        log_info("sensor is static!!");
    }
#endif

}
#endif

/*************************************************************************************************/
/*!
 *  \brief      支持进入测试盒可连接状态，用于频偏校准等
 *
 *  \param      [in]
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
#if FMY_SUPPORT_TEST_BOX_MODE
//控制是否可以广播给测试盒连接(广播包中要带名字)
static const char fmy_test_box_name[] = "fmy_testbox_mode";
static bool fmy_enter_testbox_mode(uint8_t enable)
{
    log_info(">>>test to enable testbox:%d", enable);
    __fydata->testbox_mode_enable = enable;
    fmy_set_adv_enable(0);

    if (!enable) {
        fmy_systerm_reset(0);
        return true;
    }

    __fydata->pairing_mode_enable = enable;

    uint8_t offset = 0;
    uint8_t *buf = fmy_adv_data;

    offset += make_eir_packet_val(&buf[offset], offset, HCI_EIR_DATATYPE_FLAGS, FLAGS_GENERAL_DISCOVERABLE_MODE | FLAGS_EDR_NOT_SUPPORTED, 1);

    ble_comm_set_config_name(fmy_test_box_name, 0);
    char *gap_name = fmy_test_box_name;
    uint8_t name_len = strlen(gap_name);
    uint8_t vaild_len = ADV_RSP_PACKET_MAX - (offset + 2);
    if (name_len > vaild_len) {
        name_len = vaild_len;
    }

    offset += make_eir_packet_data(&buf[offset], offset, HCI_EIR_DATATYPE_COMPLETE_LOCAL_NAME, (void *)gap_name, name_len);

    if (offset > ADV_RSP_PACKET_MAX) {
        log_info("***adv_data overflow!!!!!!\n");
        return false;
    }
    log_info("testbox_adv_data(%d):", offset);
    log_info_hexdump(buf, offset);

    uint8_t tmp_ble_addr[6];
    ble_op_set_own_address_type(0);//use public
    memcpy(tmp_ble_addr, bt_get_mac_addr(), 6);
    le_controller_set_mac((void *)tmp_ble_addr);
    log_info("public mac addr:");
    log_info_hexdump(tmp_ble_addr, 6);

    fmy_server_adv_config.adv_data_len = offset;
    fmy_server_adv_config.adv_data = fmy_adv_data;
    fmy_server_adv_config.rsp_data_len = 0;
    fmy_server_adv_config.rsp_data = fmy_scan_rsp_data;

    fmy_server_adv_config.adv_auto_do = 0;
    fmy_server_adv_config.adv_type = ADV_IND;
    fmy_server_adv_config.adv_channel = ADV_CHANNEL_ALL;
    fmy_server_adv_config.adv_interval = 0x30;
    //ble_gatt_server_set_adv_config(&fmy_server_adv_config);

    log_info(">>>enable testbox adv");
    fmy_set_adv_enable(1);
    return true;

}
#endif

/*************************************************************************************************/
/*!
 *  \brief      按键事件消息处理
 *
 *  \param      [in]
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
void fmy_ble_key_event_handler(uint8_t event_type, uint8_t key_value)
{
    log_info("%s: event= %d,key= %d", __FUNCTION__, event_type, key_value);

    if (event_type == KEY_EVENT_DOUBLE_CLICK) {
        //双击按键
        switch (key_value) {
        case TCFG_ADKEY_VALUE0:
#if FMY_DEBUG_TEST_MOTION_DETETION
            if (motion_test_flag) {
                sensor_init();
                motion_test_id = sys_timer_add(NULL, fmy_test_get_send_sensor_data, 10000);
            } else {
                sys_timer_del(motion_test_id);
                motion_test_id = 0;
                sensor_deinit();
            }
            motion_test_flag = !motion_test_flag;
#endif
            break;

        case TCFG_ADKEY_VALUE1:
#if FMY_SUPPORT_TEST_BOX_MODE
            if (__fydata->adv_fmna_state == FMNA_SM_PAIR) {
                fmy_enter_testbox_mode(1);
            }
#endif
            break;

        case TCFG_ADKEY_VALUE2:
#if FMY_SUPPORT_TEST_BOX_MODE
            if (__fydata->testbox_mode_enable) {
                fmy_enter_testbox_mode(0);
            }
#endif
            break;

        }
    }

    if (event_type == KEY_EVENT_CLICK) {
        //单击按键
        switch (key_value) {
        case TCFG_ADKEY_VALUE0:

            break;

        case TCFG_ADKEY_VALUE1:
        case TCFG_ADKEY_VALUE7:
#if FMY_FMCA_TEST_MODE
            log_info(">>>test to low battery");
            fmy_test_switch_battery_level(BAT_STATE_CRITICALLY_LOW);
#endif
            break;

        case TCFG_ADKEY_VALUE3:
        case TCFG_ADKEY_VALUE8:
#if FMY_FMCA_TEST_MODE
            log_info(">>>test to enable serialnumber_lookup read");
            fmna_paired_serialnumber_lookup_enable(1);
#endif
            break;

        default:
            break;
        }
    }

    if (event_type == KEY_EVENT_TRIPLE_CLICK) {
        //三击按键
        switch (key_value) {
        case TCFG_ADKEY_VALUE0:
            break;

        case TCFG_ADKEY_VALUE7:
            log_info(">>>test to full battery");
            fmy_test_switch_battery_level(BAT_STATE_FULL);
            break;

        case TCFG_ADKEY_VALUE3:
        case TCFG_ADKEY_VALUE8:
            log_info(">>>test to disable serialnumber_lookup read");
            fmna_paired_serialnumber_lookup_enable(0);
            break;

        default:
            break;
        }
    }

    if (event_type == KEY_EVENT_FOURTH_CLICK) {
        //四击按键
        switch (key_value) {
        case TCFG_ADKEY_VALUE0:
            if (fmna_connection_is_fmna_paired() == true) {
                log_info(">>>test to reset accessory");
                fmy_info_save_before_factory_reset();
                fmna_plaform_reset_config();
                fmy_sound_set_effect(1, 150);
                fmy_fmna_set_softoff(1);
                //fmy_systerm_reset(30);
            }
            break;

        case TCFG_ADKEY_VALUE1:
        case TCFG_ADKEY_VALUE7:
        case TCFG_ADKEY_VALUE3:
        case TCFG_ADKEY_VALUE8:
        default:
            break;
        }
    }

#if FMY_PRODUCT_TEST_MODE
    if (event_type == KEY_EVENT_FIRTH_CLICK) {
        //四击按键
        switch (key_value) {
        case TCFG_ADKEY_VALUE0:
            log_info(">>>enter prodcut test PA 0 lev");
            extern void bt_pags_ctl_api(u8 recfg_en, u8 lev);
            bt_pags_ctl_api(1, 0);
            break;

        case TCFG_ADKEY_VALUE1:
        case TCFG_ADKEY_VALUE7:
        case TCFG_ADKEY_VALUE3:
        case TCFG_ADKEY_VALUE8:
        default:
            break;
        }
    }
#endif

    if (event_type == KEY_EVENT_LONG) {
        switch (key_value) {
        case TCFG_ADKEY_VALUE0:
            if (fmna_connection_is_fmna_paired() == false) {
                log_info("user set accessory softoff");
                fmy_fmna_set_softoff(0);
            }
            break;

        default:
            break;
        }
    }

    if (event_type == KEY_EVENT_CLICK || event_type == KEY_EVENT_LONG) {
#ifdef LED_KEY_GAPIO_PORT
        gpio_write(LED_KEY_GAPIO_PORT, PORT_VALUE_HIGH);
        sys_timeout_add(0, (void *)fmy_led_timeout_handle, 500);
#endif
    }

}

#endif



