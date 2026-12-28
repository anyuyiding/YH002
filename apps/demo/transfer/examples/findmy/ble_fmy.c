/*********************************************************************************************
    *   Filename        : ble_fmy.c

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
#include "key.h"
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
//#include "gatt_common/le_gatt_common.h"
#include "gsensor/fmy/gsensor_api.h"
#include "ble_fmy.h"
#include "ble_fmy_profile.h"
#include "my_malloc.h"
#include "ble_fmy_ota.h"
#include "ble_fmy_fmna.h"
#include "fmna_api.h"
#include "app_ble_spp_api.h"

#if (CONFIG_APP_FINDMY)  || (CONFIG_APP_FMY_FHN_DUAL)

#if FMY_DEBUG_PRINT_EN
#define log_info(x, ...)  printf("[BLE_FMY]" x "\r\n", ## __VA_ARGS__)
/* #define log_info(x, ...)  r_printf("[BLE_FMY]" x "\r\n", ## __VA_ARGS__) */
#define log_info_hexdump  put_buf

#else
#define log_info(...)
#define log_info_hexdump(...)
#endif

extern void swapX(const uint8_t *src, uint8_t *dst, int len);
extern bool get_remote_test_flag();

//配对绑定输入passkey 加密
#define PASSKEY_ENABLE             0

//测试NRF连接,工具不会主动发起交换流程,需要手动操作; 但设备可配置主动发起MTU长度交换请求
#define ATT_MTU_REQUEST_ENALBE     0    /*配置1,就是设备端主动发起交换*/

//ATT缓存的buffer支持缓存数据包个数
#define ATT_PACKET_NUMS_MAX       (4)  //need 1k

//ATT缓存的buffer大小,  note: need >= 23,可修改
#define ATT_LOCAL_PAYLOAD_SIZE    ATT_LOCAL_MTU_SIZE//50//247//(512)//(517)              //note: need >= 20
#define ATT_SEND_CBUF_SIZE        (ATT_PACKET_NUMS_MAX * (ATT_PACKET_HEAD_SIZE + ATT_LOCAL_MTU_SIZE))
#define ATT_RAM_BUFSIZE           ATT_SEND_CBUF_SIZE
static u8 att_ram_buffer[ATT_RAM_BUFSIZE] __attribute__((aligned(4)));

// 广播周期 (unit:0.625ms)
#define ADV_INTERVAL_MIN          (160 * 5)//
// FMY最大连接数，不可修改
#define FMY_MAX_CONNECTIONS       2

//******************************************************************************************
fmy_glb_t  fmy_global_data;
fmy_vm_t fmy_vm_info;
//******************************************************************************************

#define  FMY_UPDATE_PARAM_PERIOD      30000  // FMY连接参数更新周期

//******************************************************************************************
#if (CONFIG_APP_FMY_FHN_DUAL)
extern void google_fhn_protocol_init(void);
extern void google_fhn_protocol_exit(void);

//谷歌fhn是否初始化
u8 google_protocol_exit_flag = 1;
#endif /*(CONFIG_APP_FMY_FHN_DUAL)*/
//******************************************************************************************

//---------------
//连接参数更新请求设置
//是否使能参数请求更新,0--disable, 1--enable
#define FMY_CONNECTION_UPDATE_ENABLE      1  //0--disable, 1--enable

//用户可以选择在空闲的时候 主动请求手机更新连接参数 快速降低功耗
static const struct conn_update_param_t fmy_connection_param_table = {792, 792, 0, 800};

static u16 fmy_cur_con_handle;//记录最新的连接handle
//static u8  fmy_cur_remote_address_info[7];//remote's address
void *fmy_ble_hdl = NULL;
void *fmy_second_ble_hdl = NULL;
ble_state_e fmy_ble_state;
u8 fmna_dont_adv = 0;
static fmy_conn_info_t fmy_conn_info[FMY_MAX_CONNECTIONS];

static const char *FMY_cur_name = NULL;
static const char the_original_Name[] = "Find My Accessory";//"Accessory- Find My.";
static const char the_suffix_Name[] = "Acce- Find My.";

static const char FMY_ManufacturerName[64] = USER_FMY_MANUFACTURER_NAME;
static const char FMY_ModelName[64] = USER_FMY_MODEL_NAME;

static const uint8_t FMY_AccessoryCategory[8] = {USER_FMY_ACESSORY_CATEGROY, 0, 0, 0, 0, 0, 0, 0};
static const uint8_t read_tx_power_level = USER_FMY_TX_POWER_LEVEL;//The Bluetooth LE transmit power level of the accessory shall be fixed at ≥ +4dBm

static const uint8_t fmy_battery_type = USER_FMY_BATTERY_TYPE;

//set capability
static const uint8_t FMY_AccessoryCapabilities[4] = {
    (FMY_CAPABILITY_SUPPORTS_PLAY_SOUND

#if FMY_OTA_SUPPORT_CONFIG
    | FMY_CAPABILITY_SUPPORTS_FW_UPDATE_SERVICE
#endif

#if TCFG_GSENSOR_ENABLE
    | FMY_CAPABILITY_SUPPORTS_MOTION_DETECTOR_UT
#endif

    | FMY_CAPABILITY_SUPPORTS_SN_LOOKUP_BY_BLE),
    0x00, 0x00, 0x00
};

#define FMY_CHECK_CAPABILITIES(bit)   ((FMY_AccessoryCapabilities[0] & bit) != 0)
//-------------------------------------------------------------------------------------
//-------------------------------------------------------------------------------------
static uint16_t fmy_att_read_callback(void *ble_hdl, hci_con_handle_t connection_handle, uint16_t att_handle, uint16_t offset, uint8_t *buffer, uint16_t buffer_size);
static int fmy_att_write_callback(void *ble_hdl, hci_con_handle_t connection_handle, uint16_t att_handle, uint16_t fmyaction_mode, uint16_t offset, uint8_t *buffer, uint16_t buffer_size);
static int fmy_event_packet_handler(int event, u8 *packet, u16 size, u8 *ext_param);
extern int fmy_set_adv_enable(u8 enable);
static int fmy_set_adv_mode(uint8_t mode);
static int fmy_get_static_mac(uint8_t *mac);
static int fmy_set_static_mac(uint8_t *mac);
static int fmy_disconnect(uint16_t conn_handle, uint8_t reason);
//-------------------------------------------------------------------------------------

static const fmna_att_handle_t fmna_att_handle_table = {
    .pairing_control_point_handle = ATT_CHARACTERISTIC_4F860001_943B_49EF_BED4_2F730304427A_01_VALUE_HANDLE,
    .owner_cfg_control_point_handle = ATT_CHARACTERISTIC_4F860002_943B_49EF_BED4_2F730304427A_01_VALUE_HANDLE,
    .owner_info_porint_handle = ATT_CHARACTERISTIC_4F860004_943B_49EF_BED4_2F730304427A_01_VALUE_HANDLE,
    .non_owner_control_point_handle = ATT_CHARACTERISTIC_4F860003_943B_49EF_BED4_2F730304427A_01_VALUE_HANDLE,
    .debug_control_point_handle = ATT_CHARACTERISTIC_4F860005_943B_49EF_BED4_2F730304427A_01_VALUE_HANDLE,
    .firmware_update_handle = ATT_CHARACTERISTIC_94110001_6D9B_4225_A4F1_6A4A7F01B0DE_01_VALUE_HANDLE,
};

//============================================================================================
bool fmy_check_capabilities_is_enalbe(uint8_t cap)
{
    if (FMY_CHECK_CAPABILITIES(cap)) {
        return true;
    } else {
        return false;
    }
}

/*************************************************************************************************/
/*!
 *  \brief      vm 信息存储
 *
 *  \param      [in] info, rw_flag:0-read,1-write
 *
 *  \return     true or false
 *
 *  \note
 */
/*************************************************************************************************/
#define	FMY_VM_HEAD_TAG (0xA1)
bool fmy_vm_deal(fmy_vm_t *info, uint8_t rw_flag)
{
    int ret;
    int vm_len = sizeof(fmy_vm_t);

    log_info("-fmy_info vm_do:%d", rw_flag);

    if (rw_flag == 0) {
        ret = syscfg_read(CFG_FMY_INFO, (uint8_t *)info, vm_len);
        if (!ret) {
            log_info("-null--");
        } else {
            if (FMY_VM_HEAD_TAG == info->head_tag) {
                log_info("-exist--");
                log_info_hexdump((uint8_t *)info, vm_len);
                return true;
            }
        }
        memset(info, 0, vm_len);
        info->head_tag = FMY_VM_HEAD_TAG;
        return false;

    } else {
        syscfg_write(CFG_FMY_INFO, (uint8_t *)info, vm_len);
        log_info("-write--");
        log_info_hexdump((uint8_t *)info, vm_len);
        return true;
    }
}


/*************************************************************************************************/
/*!
 *  \brief      控制profile 的character的可见性模式
 *
 *  \param      [in]
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
static void fmy_set_profile_switch(void *ble_hdl, uint8_t mode)
{
    log_info("%s: %d", __FUNCTION__, mode);
    __fydata->profile_mode = mode;
    uint8_t fw_update_enable = 0;

    if (FMY_CHECK_CAPABILITIES(FMY_CAPABILITY_SUPPORTS_FW_UPDATE_SERVICE)) {
        fw_update_enable = 1;
    }

    switch (mode) {
    case PROFILE_MODE_UNPAIR:
        log_info("profile unpair");
        app_ble_att_handle_clear(ble_hdl);
        app_ble_att_handle_enable(ble_hdl, UNPAIR_CONTROL_START_HANDLE, UNPAIR_CONTROL_END_HANDLE, true);
#if FMY_FMCA_TEST_MODE
        app_ble_att_handle_enable(ble_hdl, CFG_CONTROL_START_HANDLE, CFG_CONTROL_END_HANDLE, false);
#else
        app_ble_att_handle_enable(ble_hdl, CFG_CONTROL_START_HANDLE, CFG_CONTROL_END_HANDLE, true);//打开cfg_control,fix接收配对过程可以取消配对
#endif
        app_ble_att_handle_enable(ble_hdl, NON_OWNER_CONTROL_START_HANDLE, NON_OWNER_CONTROL_END_HANDLE, false);
        app_ble_att_handle_enable(ble_hdl, PAIRED_OWNER_INFO_START_HANDLE, PAIRED_OWNER_INFO_END_HANDLE, false);
        app_ble_att_handle_enable(ble_hdl, DEBUG_CONTROL_START_HANDLE, DEBUG_CONTROL_END_HANDLE, FMY_DEBUG_SERVICE_ENABLE);
        app_ble_att_handle_enable(ble_hdl, FW_UPDATE_START_HANDLE, FW_UPDATE_END_HANDLE, fw_update_enable);
        break;

    case PROFILE_MODE_OWNER:
        log_info("profile owner");
        app_ble_att_handle_clear(ble_hdl);
        app_ble_att_handle_enable(ble_hdl, UNPAIR_CONTROL_START_HANDLE, UNPAIR_CONTROL_END_HANDLE, false);
        app_ble_att_handle_enable(ble_hdl, CFG_CONTROL_START_HANDLE, CFG_CONTROL_END_HANDLE, true);
        app_ble_att_handle_enable(ble_hdl, NON_OWNER_CONTROL_START_HANDLE, NON_OWNER_CONTROL_END_HANDLE, true);
        app_ble_att_handle_enable(ble_hdl, PAIRED_OWNER_INFO_START_HANDLE, PAIRED_OWNER_INFO_END_HANDLE, true);
        app_ble_att_handle_enable(ble_hdl, DEBUG_CONTROL_START_HANDLE, DEBUG_CONTROL_END_HANDLE, FMY_DEBUG_SERVICE_ENABLE);
        app_ble_att_handle_enable(ble_hdl, FW_UPDATE_START_HANDLE, FW_UPDATE_END_HANDLE, fw_update_enable);
        break;

    case PROFILE_MODE_NON_OWNER:
        log_info("profile no owner");
        app_ble_att_handle_clear(ble_hdl);
        app_ble_att_handle_enable(ble_hdl, UNPAIR_CONTROL_START_HANDLE, UNPAIR_CONTROL_END_HANDLE, false);
        app_ble_att_handle_enable(ble_hdl, CFG_CONTROL_START_HANDLE, CFG_CONTROL_END_HANDLE, false);
        app_ble_att_handle_enable(ble_hdl, NON_OWNER_CONTROL_START_HANDLE, NON_OWNER_CONTROL_END_HANDLE, true);
        app_ble_att_handle_enable(ble_hdl, PAIRED_OWNER_INFO_START_HANDLE, PAIRED_OWNER_INFO_END_HANDLE, true);
        app_ble_att_handle_enable(ble_hdl, DEBUG_CONTROL_START_HANDLE, DEBUG_CONTROL_END_HANDLE, FMY_DEBUG_SERVICE_ENABLE);
        app_ble_att_handle_enable(ble_hdl, FW_UPDATE_START_HANDLE, FW_UPDATE_END_HANDLE, false);
        break;

    case PROFILE_MODE_SEPARATED:
        log_info("profile separated");
        app_ble_att_handle_clear(ble_hdl);
        app_ble_att_handle_enable(ble_hdl, UNPAIR_CONTROL_START_HANDLE, UNPAIR_CONTROL_END_HANDLE, false);
        app_ble_att_handle_enable(ble_hdl, CFG_CONTROL_START_HANDLE, CFG_CONTROL_END_HANDLE, false);
        app_ble_att_handle_enable(ble_hdl, NON_OWNER_CONTROL_START_HANDLE, NON_OWNER_CONTROL_END_HANDLE, true);
        app_ble_att_handle_enable(ble_hdl, PAIRED_OWNER_INFO_START_HANDLE, PAIRED_OWNER_INFO_END_HANDLE, false);
        app_ble_att_handle_enable(ble_hdl, DEBUG_CONTROL_START_HANDLE, DEBUG_CONTROL_END_HANDLE, FMY_DEBUG_SERVICE_ENABLE);
        app_ble_att_handle_enable(ble_hdl, FW_UPDATE_START_HANDLE, FW_UPDATE_END_HANDLE, fw_update_enable);
        break;

    case PROFILE_MODE_NEARBY:
    default:
        log_info("profile nearby");
        app_ble_att_handle_clear(ble_hdl);
        app_ble_att_handle_enable(ble_hdl, UNPAIR_CONTROL_START_HANDLE, UNPAIR_CONTROL_END_HANDLE, false);
        app_ble_att_handle_enable(ble_hdl, CFG_CONTROL_START_HANDLE, CFG_CONTROL_END_HANDLE, false);
        app_ble_att_handle_enable(ble_hdl, NON_OWNER_CONTROL_START_HANDLE, NON_OWNER_CONTROL_END_HANDLE, false);
        app_ble_att_handle_enable(ble_hdl, PAIRED_OWNER_INFO_START_HANDLE, PAIRED_OWNER_INFO_END_HANDLE, false);
        app_ble_att_handle_enable(ble_hdl, DEBUG_CONTROL_START_HANDLE, DEBUG_CONTROL_END_HANDLE, FMY_DEBUG_SERVICE_ENABLE);
        app_ble_att_handle_enable(ble_hdl, FW_UPDATE_START_HANDLE, FW_UPDATE_END_HANDLE, fw_update_enable);
        break;
    }
}

/*************************************************************************************************/
/*!
 *  \brief      更新电量
 *
 *  \param      [in]
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
void fmy_update_battery_level(void)
{

#if TCFG_ADC_VBAT_CH_EN
    extern uint8_t app_power_get_vbat_percent(void);
    uint8_t  bat_level = app_power_get_vbat_percent();//0%~100%
    log_info("read vbat:%d\n", bat_level);

    fmna_dont_adv = 0;
    if (bat_level > 80) {
        __fydata->battery_level = BAT_STATE_FULL;
    } else if (bat_level < 20) {
        __fydata->battery_level = BAT_STATE_CRITICALLY_LOW;
        if (bat_level < 10) {
            fmy_set_adv_enable(0);
            fmna_dont_adv = 1;
        }
    } else if (bat_level < 40) {
        __fydata->battery_level = BAT_STATE_LOW;
    } else {
        __fydata->battery_level = BAT_STATE_MEDIUM;
    }
#else
    __fydata->battery_level = BAT_STATE_FULL;
#endif

    log_info("%s,bat_lev= %d", __FUNCTION__, __fydata->battery_level);
}


static void fmy_check_connect_remote(void *ble_hdl, u8 addr_type, u8 *addr)
{
    uint8_t temp_addr[6];
    swapX(addr, temp_addr, 6);
    if (fmna_pm_peer_count() && fmna_connection_is_fmna_paired()) {
        if (ble_list_check_addr_is_exist(temp_addr, addr_type)) {
            log_info("remote in list");
        } else {
            log_info("remote not in list");
        }
        fmy_set_profile_switch(ble_hdl, PROFILE_MODE_NON_OWNER);
    } else {
        log_info("device no pair");
        fmy_set_profile_switch(ble_hdl, PROFILE_MODE_UNPAIR);
    }
}

void fmy_print_conn_info(const fmy_conn_info_t *conn_info_array, int array_size)
{
    log_info(">>>>>>>>print fmy curretn connect info");
    for (int i = 0; i < array_size; i++) {
        log_info("Index: %d, conn_hdl: %u, timer_id: %u, interval: %d, update_flag: %u",
                 i, conn_info_array[i].conn_hdl, conn_info_array[i].timer_id,
                 conn_info_array[i].interval, conn_info_array[i].update_flag);
    }
}

int fmy_get_index_by_conn_handle(u16 conn_handle)
{
    for (int i = 0; i < FMY_MAX_CONNECTIONS; i++) {
        if (fmy_conn_info[i].conn_hdl == conn_handle) {
            return i;  // 返回匹配的索引
        }
    }
    // 未找到匹配的 conn_handle
    return -1;
}

static void fmy_send_request_connect_parameter(void *connection_handle)
{
    log_info("fmy_send_request_connect_parameter");
    struct conn_update_param_t param = fmy_connection_param_table; //static ram
    int index = fmy_get_index_by_conn_handle((u16) connection_handle);
    if (index != -1) {
        if (fmy_conn_info[index].update_flag && fmy_conn_info[index].interval < param.interval_min) {
            fmy_conn_info[index].update_flag = 0;
            log_info("fmy update connect parameter request success:-%d-%d-%d-%d-\n", param.interval_min, param.interval_max, param.latency, param.timeout);
            ble_op_conn_param_request(fmy_conn_info[index].conn_hdl, &fmy_connection_param_table);
            return;
        } else {
            fmy_conn_info[index].update_flag = 1;
        }
    }
}

static void fmy_send_connect_update_task_deal(u16 conn_handle)
{
    u32 t_conn_handle = conn_handle;
    int i = fmy_get_index_by_conn_handle(conn_handle);
    if (i != -1) {
        u16 _timer_id = fmy_conn_info[i].timer_id;
        if (!_timer_id) {
            fmy_conn_info[i].timer_id = sys_timer_add((void *)t_conn_handle, fmy_send_request_connect_parameter, FMY_UPDATE_PARAM_PERIOD);
        } else {
            sys_timer_del(_timer_id);
            fmy_conn_info[i].timer_id = 0;
        }
    }
}

static void fmy_connect_info_update(u16 conn_handle, u16 interval)
{
    log_info("fmy connect_info_update");
    int empty_slot = -1;  // 用于记录空闲的槽位索引

    // 遍历 fmy_conn_info 数组，查找空闲槽位或已存在的 conn_handle
    for (int i = 0; i < FMY_MAX_CONNECTIONS; i++) {
        if (fmy_conn_info[i].conn_hdl == conn_handle) {
            // 已存在的 conn_handle，更新 interval 值
            fmy_conn_info[i].interval = interval;
            fmy_print_conn_info(fmy_conn_info, FMY_MAX_CONNECTIONS);
            return;
        } else if (fmy_conn_info[i].conn_hdl == 0 && empty_slot == -1) {
            // 空闲槽位，记录空闲槽位索引
            empty_slot = i;
        }
    }

    if (empty_slot != -1) {
        // 存入元素到空闲槽位
        fmy_conn_info[empty_slot].conn_hdl = conn_handle;
        fmy_conn_info[empty_slot].interval = interval;
        fmy_print_conn_info(fmy_conn_info, FMY_MAX_CONNECTIONS);
    } else {
        // 没有空闲槽位，无法存入新元素
        log_info("fmy_conn_info is full");
    }
}

static void fmy_connect_info_delete(u16 conn_handle)
{
    log_info("fmy connect_info_delete");
    int i = fmy_get_index_by_conn_handle(conn_handle);
    if (i != -1) {
        // 找到匹配的 conn_handle，执行删除操作
        fmy_conn_info[i].conn_hdl = 0;
        fmy_conn_info[i].interval = 0;
        fmy_conn_info[i].timer_id = 0;
        fmy_conn_info[i].update_flag = 0;
        fmy_print_conn_info(fmy_conn_info, FMY_MAX_CONNECTIONS);
        return;
    }
    // 未找到匹配的 conn_handle
    log_info("No matching conn_handle found in fmy_conn_info");
}

static void fmy_sm_event_cbk_handler(void *ble_hdl, uint8_t packet_type, uint16_t channel, uint8_t *packet, uint16_t size)
{
    sm_just_event_t *event = (void *)packet;
    u32 tmp32;
    switch (packet_type) {
    case HCI_EVENT_PACKET:
        switch (hci_event_packet_get_type(packet)) {
        case SM_EVENT_JUST_WORKS_REQUEST:
            //发送接受配对命令sm_just_works_confirm,否则不发
            sm_just_works_confirm(sm_event_just_works_request_get_handle(packet));
            log_info("%04x->Just Works Confirmed.\n", event->con_handle);
            if (!fmna_connection_pair_request_check(event->con_handle)) {
                //设备已被绑定，则不允许再次走配对绑定流程
                log_info("reject new pair request!!!");
            }
            break;

        case SM_EVENT_PASSKEY_DISPLAY_NUMBER:
            log_info_hexdump(packet, size);
            memcpy(&tmp32, event->data, 4);
            log_info("%04x->Passkey display: %06u.\n", event->con_handle, tmp32);
            break;

        case SM_EVENT_PASSKEY_INPUT_NUMBER:
            tmp32 = 888888;
            log_info("%04x->Passkey input: %06u.\n", event->con_handle, tmp32);
            sm_passkey_input(event->con_handle, tmp32); /*update passkey*/
            break;

        case SM_EVENT_PAIR_PROCESS:
            log_info("%04x->===Pair_process,sub= %02x\n", event->con_handle, event->data[0]);
            put_buf(event->data, 4);
            break;
        }
        break;
    }
}

static void fmy_event_cbk_packet_handler(void *ble_hdl, uint8_t packet_type, uint16_t channel, uint8_t *packet, uint16_t size)
{
    int mtu;
    uint16_t tmp16;
    uint16_t con_handle;

    switch (packet_type) {
    case HCI_EVENT_PACKET:
        switch (hci_event_packet_get_type(packet)) {
        case ATT_EVENT_CAN_SEND_NOW:
            break;
        case ATT_EVENT_HANDLE_VALUE_INDICATION_COMPLETE:
            if (app_ble_get_hdl_con_handle(ble_hdl) != little_endian_read_16(packet, 3)) {
                break;
            }
            log_info("ATT_EVENT_HANDLE_VALUE_INDICATION_COMPLETE\n");
            log_info("INDICATION_COMPLETE:con_handle= %04x,att_handle= %04x", \
                     little_endian_read_16(packet, 3), little_endian_read_16(packet, 5));
            fmna_gatt_platform_recieve_indication_response(little_endian_read_16(packet, 3), little_endian_read_16(packet, 5));
            break;
        case HCI_EVENT_LE_META:
            switch (hci_event_le_meta_get_subevent_code(packet)) {
            case HCI_SUBEVENT_LE_CONNECTION_COMPLETE: {
                if (app_ble_get_hdl_con_handle(ble_hdl) != little_endian_read_16(packet, 4)) {
                    break;
                }
                if (!hci_subevent_le_enhanced_connection_complete_get_role(packet)) {
                    break;
                }

                if (BT_OP_SUCCESS != packet[3]) {
                    switch (packet[3]) {
                    case BT_ERR_ADVERTISING_TIMEOUT:
                        log_info("DIRECT_ADV TO!\n");
                        fmy_ble_state = BLE_ST_IDLE;
                        break;

                    default:
                        log_info("CONNECTION FAIL!!! %0x\n", packet[3]);
                        fmy_ble_state = BLE_ST_IDLE;
                        break;
                    }
                    // __gatt_server_check_auto_adv();
                    break;
                }

                fmy_cur_con_handle = little_endian_read_16(packet, 4);
                tmp16 = little_endian_read_16(packet, 14 + 0);//interval
                __fydata->adv_fmna_state = FMNA_SM_CONNECTING;

                log_info("connection_handle:%04x, rssi= %d", fmy_cur_con_handle, ble_vendor_get_peer_rssi(fmy_cur_con_handle));
                log_info("peer_address_info:");
                log_info_hexdump(&packet[7], 7);

#if FMY_PRODUCT_TEST_MODE
                //产测通信密钥计算
                fmy_product_test_caculate_k_value(&packet[8], 6);
                //连接后恢复功率配置
                log_info(">>>enter prodcut test conn close PA change");
                extern void bt_pags_ctl_api(u8 recfg_en, u8 lev);
                bt_pags_ctl_api(0, 0);
#endif
                log_info("con_interval = %d", little_endian_read_16(packet, 14 + 0));
                log_info("con_latency = %d", little_endian_read_16(packet, 14 + 2));
                log_info("cnn_timeout = %d", little_endian_read_16(packet, 14 + 4));

                fmy_fmna_timer_softoff_enable(0);
                //ble_comm_set_config_name(the_suffix_Name, 0);
                FMY_cur_name = the_suffix_Name;
                //memcpy(fmy_cur_remote_address_info, &packet[7], 7);
                fmy_check_connect_remote(ble_hdl, packet[7], &packet[8]);
                fmna_connection_connected_handler(fmy_cur_con_handle, tmp16);

#if FMY_CONNECTION_UPDATE_ENABLE
                fmy_connect_info_update(fmy_cur_con_handle, tmp16);
                fmy_send_connect_update_task_deal(fmy_cur_con_handle);
#endif
#if ATT_MTU_REQUEST_ENALBE
                att_server_set_exchange_mtu(fmy_cur_con_handle);/*主动请求MTU长度交换*/
#endif
#if TCFG_SYS_LVD_EN && FMY_FMCA_TEST_MODE == 0
                fmy_update_battery_level();
#endif
                fmy_ble_state = BLE_ST_CONNECT;

#if (CONFIG_APP_FMY_FHN_DUAL)
                if ((!fmna_connection_is_fmna_paired()) && google_protocol_exit_flag) {
                    //苹果fmy配网过程失能谷歌fhn
                    google_fhn_protocol_exit();
                    google_protocol_exit_flag = 0;
                }
#endif
                break;
            }

            case HCI_SUBEVENT_LE_CONNECTION_UPDATE_COMPLETE: {

                // 过滤除了fmy链路的其他链路更新操作
                if (app_ble_get_hdl_con_handle(ble_hdl) != little_endian_read_16(packet, 4)) {
                    break;
                }

                log_info_hexdump(packet, size);
                log_info("conn_param update_complete:%04x", little_endian_read_16(packet, 4));
                log_info("update_interval = %d", little_endian_read_16(packet, 6 + 0));
                log_info("update_latency = %d", little_endian_read_16(packet, 6 + 2));
                log_info("update_timeout = %d", little_endian_read_16(packet, 6 + 4));
                fmna_connection_conn_param_update_handler(little_endian_read_16(packet, 4), little_endian_read_16(packet, 6 + 0));

#if FMY_CONNECTION_UPDATE_ENABLE
                fmy_connect_info_update(little_endian_read_16(packet, 4), little_endian_read_16(packet, 6 + 0));
#endif
                break;
            }
            }
            break;

        case HCI_EVENT_DISCONNECTION_COMPLETE:
            log_info("disconnect_handle:%04x,reason= %02x", little_endian_read_16(packet, 3), packet[5]);
            if (fmy_cur_con_handle == little_endian_read_16(packet, 3)) {
                fmy_cur_con_handle = 0;
            }

#if FMY_CONNECTION_UPDATE_ENABLE
            fmy_send_connect_update_task_deal(little_endian_read_16(packet, 3));
            fmy_connect_info_delete(little_endian_read_16(packet, 3));
#endif
            fmna_connection_disconnected_handler(little_endian_read_16(packet, 3), little_endian_read_16(packet, 5));
            fmy_fmna_timer_softoff_enable(1);
            fmy_ble_state = BLE_ST_DISCONN;
            break;
        case HCI_EVENT_ENCRYPTION_CHANGE:
            if (app_ble_get_hdl_con_handle(ble_hdl) != little_endian_read_16(packet, 3)) {
                break;
            }
            con_handle = little_endian_read_16(packet, 3);
            log_info("ENCRYPTION_CHANGE:handle=%04x,state=%d,process =%d", con_handle, packet[2], packet[3]);
            if (packet[2] == 0) {
                log_info("BOND OK");
                /* ble_comm_set_config_name(the_original_Name, 0); */
                FMY_cur_name = the_original_Name;
                if (fmna_connection_is_fmna_paired()) {
                    log_info("the same apple_id connect");
                    //绑定后的配置，默认进入owner访问,不同手机用绑定的apple id，也可以加密成功的
                    fmy_set_profile_switch(ble_hdl, PROFILE_MODE_OWNER);
                }
                fmna_connection_encryption_change_complete(con_handle, true);
                fmy_pairing_timeout_stop();
            } else {
                log_info("BOND fail!!!");
                fmy_set_profile_switch(ble_hdl, PROFILE_MODE_NON_OWNER);
            }
            break;

        case ATT_EVENT_MTU_EXCHANGE_COMPLETE:
            if (app_ble_get_hdl_con_handle(ble_hdl) != little_endian_read_16(packet, 2)) {
                break;
            }
            mtu = att_event_mtu_exchange_complete_get_MTU(packet) - 3;
            log_info("con_handle= %02x, ATT MTU = %u", little_endian_read_16(packet, 2), mtu);
            if (mtu > ATT_LOCAL_MTU_SIZE) {
                mtu = ATT_LOCAL_MTU_SIZE;
            }
            fmna_gatt_set_mtu_size(little_endian_read_16(packet, 2), mtu);
            break;

        case HCI_EVENT_VENDOR_REMOTE_TEST:
            log_info("--- HCI_EVENT_VENDOR_REMOTE_TEST\n");
            break;

        case L2CAP_EVENT_CONNECTION_PARAMETER_UPDATE_RESPONSE:
            break;

        }
        break;
    }
}

//公共处理read的行为回复
static uint16_t att_read_callback_ack_handle(uint16_t offset, uint8_t *buffer, uint16_t buffer_size, uint8_t *ack_data, uint16_t ack_data_len)
{
    uint16_t ret_att_value_len = ack_data_len;

    if ((offset >= ret_att_value_len) || (offset + buffer_size) > ret_att_value_len) {
        return 0;
    }

    if (buffer && ack_data_len) {
        memcpy(buffer, &ack_data[offset], buffer_size);
        ret_att_value_len = buffer_size;
    }
    return ret_att_value_len;
}

/*************************************************************************************************/
/*!
 *  \brief      处理client 读操作
 *
 *  \param      [in]
 *
 *  \return
 *
 *  \note      profile的读属性uuid 有配置 DYNAMIC 关键字，就有read_callback 回调
 */
/*************************************************************************************************/
// ATT Client Read Callback for Dynamic Data
// - if buffer == NULL, don't copy data, just return size of value
// - if buffer != NULL, copy data and return number bytes copied
// @param con_handle of hci le connection
// @param attribute_handle to be read
// @param offset defines start of attribute value
// @param buffer
// @param buffer_size
static uint16_t fmy_att_read_callback(void *ble_hdl, hci_con_handle_t connection_handle, uint16_t att_handle, uint16_t offset, uint8_t *buffer, uint16_t buffer_size)
{
    uint16_t  att_value_len = 0;
    uint16_t handle = att_handle;

    log_info("read_callback,conn_handle =%04x, handle=%04x,buffer=%08x", connection_handle, handle, (uint32_t)buffer);

    switch (handle) {
    case ATT_CHARACTERISTIC_2a00_01_VALUE_HANDLE: {
        //const char *gap_name = ble_comm_get_gap_name();
        char *gap_name = (char *)FMY_cur_name;
        att_value_len = strlen(gap_name);

        if ((offset >= att_value_len) || (offset + buffer_size) > att_value_len) {
            break;
        }

        if (buffer) {
            memcpy(buffer, &gap_name[offset], buffer_size);
            att_value_len = buffer_size;
            log_info("\n------read gap_name: %s", gap_name);
        }
    }
    break;

    case ATT_CHARACTERISTIC_2a07_01_VALUE_HANDLE:
        log_info("read_tx_power = %d", read_tx_power_level);
        att_value_len = att_read_callback_ack_handle(offset, buffer, buffer_size, (uint8_t *)&read_tx_power_level, sizeof(read_tx_power_level));
        break;


    case ATT_CHARACTERISTIC_6AA50001_6352_4D57_A7B4_003A416FBB0B_01_VALUE_HANDLE:
        att_value_len = att_read_callback_ack_handle(offset, buffer, buffer_size, (uint8_t *)fmna_get_product_data(), 8);
        break;

    case ATT_CHARACTERISTIC_6AA50002_6352_4D57_A7B4_003A416FBB0B_01_VALUE_HANDLE:
        att_value_len = att_read_callback_ack_handle(offset, buffer, buffer_size, (uint8_t *)FMY_ManufacturerName, sizeof(FMY_ManufacturerName));
        break;

    case ATT_CHARACTERISTIC_6AA50003_6352_4D57_A7B4_003A416FBB0B_01_VALUE_HANDLE:
        att_value_len = att_read_callback_ack_handle(offset, buffer, buffer_size, (uint8_t *)FMY_ModelName, sizeof(FMY_ModelName));
        break;

    case ATT_CHARACTERISTIC_6AA50005_6352_4D57_A7B4_003A416FBB0B_01_VALUE_HANDLE:
        att_value_len = att_read_callback_ack_handle(offset, buffer, buffer_size, (uint8_t *)fmna_get_accessory_category(), 8);
        break;

    case ATT_CHARACTERISTIC_6AA50006_6352_4D57_A7B4_003A416FBB0B_01_VALUE_HANDLE:
        att_value_len = att_read_callback_ack_handle(offset, buffer, buffer_size, (uint8_t *)FMY_AccessoryCapabilities, sizeof(FMY_AccessoryCapabilities));
        break;

    case ATT_CHARACTERISTIC_6AA50007_6352_4D57_A7B4_003A416FBB0B_01_VALUE_HANDLE: {
        u32 tmp_version = fmna_version_get_fw_version();
        att_value_len = att_read_callback_ack_handle(offset, buffer, buffer_size, (uint8_t *)&tmp_version, 4);
    }
    break;

    case ATT_CHARACTERISTIC_6AA50008_6352_4D57_A7B4_003A416FBB0B_01_VALUE_HANDLE:
        att_value_len = att_read_callback_ack_handle(offset, buffer, buffer_size, (uint8_t *)fmna_version_get_network_version(), 4);
        break;

    case ATT_CHARACTERISTIC_6AA50009_6352_4D57_A7B4_003A416FBB0B_01_VALUE_HANDLE:
        att_value_len = att_read_callback_ack_handle(offset, buffer, buffer_size, (uint8_t *)&fmy_battery_type, sizeof(fmy_battery_type));
        break;

    case ATT_CHARACTERISTIC_6AA5000A_6352_4D57_A7B4_003A416FBB0B_01_VALUE_HANDLE:
        att_value_len = att_read_callback_ack_handle(offset, buffer, buffer_size, &__fydata->battery_level, sizeof(fmy_battery_type));
        break;

    case ATT_CHARACTERISTIC_4F860001_943B_49EF_BED4_2F730304427A_01_CLIENT_CONFIGURATION_HANDLE:
    case ATT_CHARACTERISTIC_4F860002_943B_49EF_BED4_2F730304427A_01_CLIENT_CONFIGURATION_HANDLE:
    case ATT_CHARACTERISTIC_4F860003_943B_49EF_BED4_2F730304427A_01_CLIENT_CONFIGURATION_HANDLE:
    case ATT_CHARACTERISTIC_4F860004_943B_49EF_BED4_2F730304427A_01_CLIENT_CONFIGURATION_HANDLE:
    case ATT_CHARACTERISTIC_4F860005_943B_49EF_BED4_2F730304427A_01_CLIENT_CONFIGURATION_HANDLE:
    case ATT_CHARACTERISTIC_94110001_6D9B_4225_A4F1_6A4A7F01B0DE_01_CLIENT_CONFIGURATION_HANDLE:
        if (buffer) {
            // buffer[0] = ble_gatt_server_characteristic_ccc_get(connection_handle, handle);
            buffer[0] = multi_att_get_ccc_config(connection_handle, handle);
            buffer[1] = 0;
        }
        att_value_len = 2;
        break;

    default:
        break;
    }

    log_info("att_value_len= %d", att_value_len);
    if (att_value_len && buffer) {
        log_info("read handle= %04x respond data(%d)", handle, att_value_len);
        log_info_hexdump(buffer, att_value_len);
    }
    return att_value_len;
}


/*************************************************************************************************/
/*!
 *  \brief      处理client write操作
 *
 *  \param      [in]
 *
 *  \return
 *
 *  \note      profile的写属性uuid 有配置 DYNAMIC 关键字，就有write_callback 回调
 */
/*************************************************************************************************/
// ATT Client Write Callback for Dynamic Data
// @param con_handle of hci le connection
// @param attribute_handle to be written
// @param fmyaction - ATT_TRANSACTION_MODE_NONE for regular writes, ATT_TRANSACTION_MODE_ACTIVE for prepared writes and ATT_TRANSACTION_MODE_EXECUTE
// @param offset into the value - used for queued writes and long attributes
// @param buffer
// @param buffer_size
// @param signature used for signed write commmands
// @returns 0 if write was ok, ATT_ERROR_PREPARE_QUEUE_FULL if no space in queue, ATT_ERROR_INVALID_OFFSET if offset is larger than max buffer

static int fmy_att_write_callback(void *ble_hdl, hci_con_handle_t connection_handle, uint16_t att_handle, uint16_t fmyaction_mode, uint16_t offset, uint8_t *buffer, uint16_t buffer_size)
{
    int result = 0;
    uint16_t handle = att_handle;

#if FMY_SUPPORT_TEST_BOX_MODE
    if (__fydata->testbox_mode_enable) {
        log_info("testbox mode write!");
        return 0;
    }
#endif

    log_info("write_callback,conn_handle =%04x, handle =%04x,size =%d", connection_handle, handle, buffer_size);

    switch (handle) {

    case ATT_CHARACTERISTIC_2a00_01_VALUE_HANDLE:
        break;

    case ATT_CHARACTERISTIC_4F860001_943B_49EF_BED4_2F730304427A_01_VALUE_HANDLE:
        log_info("---Pairing Control Point write data:%04x,%d", handle, buffer_size);
        log_info_hexdump(buffer, buffer_size > 16 ? 16 : buffer_size);
        fmna_gatt_pairing_char_authorized_write_handler(connection_handle, 0, buffer_size, buffer);
        break;
    case ATT_CHARACTERISTIC_4F860002_943B_49EF_BED4_2F730304427A_01_VALUE_HANDLE:
        log_info("---Configuration Control Point write data:%04x,%d", handle, buffer_size);
        log_info_hexdump(buffer, buffer_size);
        fmna_gatt_config_char_write_handler(connection_handle, 0, buffer_size, buffer);
        break;

    case ATT_CHARACTERISTIC_4F860003_943B_49EF_BED4_2F730304427A_01_VALUE_HANDLE:
        log_info("---Non Owner Control Point:%04x,%d", handle, buffer_size);
        log_info_hexdump(buffer, buffer_size);
        fmna_gatt_nonown_char_write_handler(connection_handle, 0, buffer_size, buffer);
        break;

    case ATT_CHARACTERISTIC_94110001_6D9B_4225_A4F1_6A4A7F01B0DE_01_VALUE_HANDLE:
        log_info("---firmware update write data:%04x,%d", handle, buffer_size);
#if FMY_OTA_SUPPORT_CONFIG
        //        log_info_hexdump(buffer, buffer_size);
        log_info_hexdump(buffer, buffer_size > 32 ? 32 : buffer_size);
        if (FMY_CHECK_CAPABILITIES(FMY_CAPABILITY_SUPPORTS_FW_UPDATE_SERVICE)) {
            fmna_gatt_uarp_char_write_handler(connection_handle, 0, buffer_size, buffer);
        }
#endif
        break;

    case ATT_CHARACTERISTIC_4F860004_943B_49EF_BED4_2F730304427A_01_VALUE_HANDLE:
        log_info("---Ower Information Control Point write data:%04x,%d", handle, buffer_size);
        log_info_hexdump(buffer, buffer_size);
        fmna_gatt_paired_owner_char_write_handler(connection_handle, 0, buffer_size, buffer);
        break;

    case ATT_CHARACTERISTIC_4F860005_943B_49EF_BED4_2F730304427A_01_VALUE_HANDLE:
        log_info("---Debug Control Point rx data:%04x,%d", handle, buffer_size);
        log_info_hexdump(buffer, buffer_size);
#if FMY_PRODUCT_TEST_MODE
        fmy_product_test_rx_handler(connection_handle, buffer, buffer_size);
        if (fmy_product_test_begin()) {
            log_info("!!!fmy product test begin!!!");
            fmy_state_idle_set_active(true); // 产测状态不进入低功耗
            fmy_product_test_set_mfr_and_model((uint8_t *)FMY_ManufacturerName, (uint8_t *)FMY_ModelName);
            break;
        }
#endif
        fmna_debug_control_point_rx_handler(connection_handle, buffer, buffer_size);
        break;


    case ATT_CHARACTERISTIC_4F860001_943B_49EF_BED4_2F730304427A_01_CLIENT_CONFIGURATION_HANDLE:
    case ATT_CHARACTERISTIC_4F860002_943B_49EF_BED4_2F730304427A_01_CLIENT_CONFIGURATION_HANDLE:
    case ATT_CHARACTERISTIC_4F860003_943B_49EF_BED4_2F730304427A_01_CLIENT_CONFIGURATION_HANDLE:
    case ATT_CHARACTERISTIC_4F860004_943B_49EF_BED4_2F730304427A_01_CLIENT_CONFIGURATION_HANDLE:
    case ATT_CHARACTERISTIC_4F860005_943B_49EF_BED4_2F730304427A_01_CLIENT_CONFIGURATION_HANDLE:
    case ATT_CHARACTERISTIC_94110001_6D9B_4225_A4F1_6A4A7F01B0DE_01_CLIENT_CONFIGURATION_HANDLE:
        /* fmy_send_connetion_updata_deal(connection_handle); */
        log_info("\n------write ccc:%04x,%02x", handle, buffer[0]);
        // ble_gatt_server_characteristic_ccc_set(connection_handle, handle, buffer[0]);
        multi_att_set_ccc_config(connection_handle, handle, buffer[0]);
        break;

    default:
        break;
    }

    return 0;
}


static void fmy_fmna_ble_hdl_init(void)
{
    if (fmy_ble_hdl == NULL) {
        fmy_ble_hdl = app_ble_hdl_alloc();
        if (fmy_ble_hdl == NULL) {
            log_info("fmy_ble_hdl alloc err !!\n");
            return;
        }
    }

    app_ble_profile_set(fmy_ble_hdl, findmy_profile_data);
    app_ble_att_read_callback_register(fmy_ble_hdl, fmy_att_read_callback);
    app_ble_att_write_callback_register(fmy_ble_hdl, fmy_att_write_callback);
    app_ble_att_server_packet_handler_register(fmy_ble_hdl, fmy_event_cbk_packet_handler);
    app_ble_hci_event_callback_register(fmy_ble_hdl, fmy_event_cbk_packet_handler);
    app_ble_l2cap_packet_handler_register(fmy_ble_hdl, fmy_event_cbk_packet_handler);
    app_ble_sm_event_callback_register(fmy_ble_hdl, fmy_sm_event_cbk_handler);
    app_ble_adv_address_type_set(fmy_ble_hdl, 1);   // adress type ramdon

    if (fmy_second_ble_hdl == NULL) {
        fmy_second_ble_hdl = app_ble_hdl_alloc();
        if (fmy_second_ble_hdl == NULL) {
            log_info("fmy_second_ble_hdl alloc err !!\n");
            return;
        }
    }

    app_ble_profile_set(fmy_second_ble_hdl, findmy_profile_data);
    app_ble_att_read_callback_register(fmy_second_ble_hdl, fmy_att_read_callback);
    app_ble_att_write_callback_register(fmy_second_ble_hdl, fmy_att_write_callback);
    app_ble_att_server_packet_handler_register(fmy_second_ble_hdl, fmy_event_cbk_packet_handler);
    app_ble_hci_event_callback_register(fmy_second_ble_hdl, fmy_event_cbk_packet_handler);
    app_ble_l2cap_packet_handler_register(fmy_second_ble_hdl, fmy_event_cbk_packet_handler);
    app_ble_sm_event_callback_register(fmy_second_ble_hdl, fmy_sm_event_cbk_handler);
    app_ble_adv_address_type_set(fmy_second_ble_hdl, 1);   // adress type ramdon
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
void fmy_bt_ble_before_start_init(void)
{
    log_info("%s", __FUNCTION__);
    // ble_comm_init((void *)&fmy_gatt_control_block);
}

void fmy_timer_debug_handle(void *prev)
{
    log_info("fmy_time_1s");
}

/*************************************************************************************************/
/*!
 *  \brief      蓝牙common初始化
 *
 *  \param      [in]
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
void apple_fmy_common_init(void)
{
    log_info("%s", __FUNCTION__);

    le_device_db_init();
    app_ble_sm_init(IO_CAPABILITY_NO_INPUT_NO_OUTPUT, SM_AUTHREQ_MITM_PROTECTION | SM_AUTHREQ_BONDING, 7, 0);
    app_ble_init();
    ble_op_multi_att_send_init(att_ram_buffer, ATT_RAM_BUFSIZE, ATT_LOCAL_PAYLOAD_SIZE);
}

/*************************************************************************************************/
/*!
 *  \brief      苹果fmy协议初始化
 *
 *  \param      [in]
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
void apple_fmy_protocol_init(void)
{
    log_info("%s", __FUNCTION__);

    __fydata->make_new_mac_flag = 1;
    __fydata->pairing_mode_enable = 0;//power on control pairing state
    __fydata->testbox_mode_enable = 0;
    fmy_vm_deal(__fy_vm, 0);

    if (__fy_vm->reset_config) {
        __fydata->pairing_mode_enable = 1;
        __fy_vm->reset_config = 0;
        fmy_vm_deal(__fy_vm, 1);
        log_info("reset config to pair adv ");
    }

    //ble_comm_set_config_name(the_suffix_Name, 0);
    FMY_cur_name = the_suffix_Name;
    __fydata->cur_con_handle = 0;
    fmy_fmna_adv_cofig_init();

    fmy_fmna_ble_hdl_init();

    //ble_gatt_server_set_profile(findmy_profile_data, sizeof(findmy_profile_data));
    ble_module_enable(1);
    log_info("capability= %02x, ota= %d", FMY_AccessoryCapabilities[0], FMY_OTA_SUPPORT_CONFIG);
    fmna_set_accessory_category(FMY_AccessoryCategory);

    //初始化时间较长，避免频繁按键消息池溢出，初始化过程先忽略按键功能
    set_key_driver_scan_enable(0); //
    fmy_fmna_init();
    set_key_driver_scan_enable(1); //

    // set findmy connect link
    /* if (config_le_hci_connection_num < FMY_MAX_CONNECTIONS) { */
    /* log_info("config_le_hci_connection_num has:%d, fmy_max_connections need:%d", config_le_hci_connection_num, FMY_MAX_CONNECTIONS); */
    /* ASSERT(0, "no enough ble conect links for findmy!!"); */
    /* } */
    fmna_connection_set_sys_max_connections(FMY_MAX_CONNECTIONS);

    //sys_timer_add(NULL, fmy_timer_debug_handle, 1000);
    fmy_enable(1);
    //fmy_enable(__fy_vm->is_open);
}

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

void fmy_bt_ble_init(void)
{
    log_info("%s", __FUNCTION__);
    log_info("ble_file: %s", __FILE__);
    log_info("cur_is_irq?%d", cpu_run_is_irq_mode());

    apple_fmy_common_init();
    apple_fmy_protocol_init();
}

/*************************************************************************************************/
/*!
 *  \brief      协议退出
 *
 *  \param      [in]
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
void apple_fmy_protocol_exit(void)
{
    u8 cnt = 5;

    log_info("%s\n", __FUNCTION__);

    fmy_enable(0); //关闭广播
    fmy_fmna_deinit(); //关闭其他外设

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
void fmy_bt_ble_exit(void)
{
    log_info("%s\n", __FUNCTION__);

    fmna_connection_disconnect_all();
    apple_fmy_protocol_exit();

    /* ble_module_enable(0); */
    /* ble_comm_exit(); */
}

/*************************************************************************************************/
/*!
 *  \brief      模块开发使能
 *
 *  \param      [in]
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
void fmy_ble_module_enable(uint8_t en)
{
    //ble_comm_module_enable(en);
}

/*************************************************************************************************/
/*!
 *  \brief      testbox 按键测试
 *
 *  \param      [in]
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
void ble_server_send_test_key_num(uint8_t key_num)
{
    if (__fydata->cur_con_handle) {
        if (get_remote_test_flag()) {
            ble_op_test_key_num(__fydata->cur_con_handle, key_num);
        } else {
            log_info("-not conn testbox\n");
        }
    }
}

u16 ble_fmy_get_con_handle(void)
{
    u16 con_handle = 0;
    con_handle = app_ble_get_hdl_con_handle(fmy_ble_hdl);
    if (con_handle) {
        return con_handle;
    }
    con_handle = app_ble_get_hdl_con_handle(fmy_second_ble_hdl);
    return con_handle;
}
#endif



