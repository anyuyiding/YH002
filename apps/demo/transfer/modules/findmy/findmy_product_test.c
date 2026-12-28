/*********************************************************************************************
    *   Filename        : findmy_product_test.c

    *   Description     :

    *   Author          : jieli

    *   Email           : jieli@zh-jieli.com

    *   Last modifiled  : 2026-0.-03

    *   Copyright:(c)JIELI  2026-2036  @ , All Rights Reserved.
*********************************************************************************************/
#include "includes.h"
#include "app_config.h"
#include "app_comm_bt.h"
#include "app_action.h"
#include "btcontroller_config.h"
#include "app_power_mg.h"
#include "msg.h"
#include "le_gatt_common.h"
#include "fmna_api.h"
#include "my_malloc.h"
#ifdef CONFIG_CPU_BD57
#include "dual_bank_updata_api_v2.h"
#endif
#include "flash_init.h"

#define LOG_TAG_CONST       FMY_PROD_TEST
#define LOG_TAG             "[FMY_PROD_TEST]"
#define LOG_ERROR_ENABLE
#define LOG_DEBUG_ENABLE
#define LOG_INFO_ENABLE
#define LOG_DUMP_ENABLE
#define LOG_CLI_ENABLE
#include "log.h"

#if FMY_PRODUCT_TEST_MODE

#define HID_RX_HANDLER_HEND_TAG             0x4A5E
#define HID_RX_HANDLER_TAIL_TAG             0xBD
#define DONGLE_OTA_VERSION                  0
#define HID_SEND_DATA_TAG_LONG              10//除了data之外的包长度
#define HID_USB_SEND_MAX                    64

#define BLE_DATA_SEND_MAX                   240
#define FMY_REQ_OTA_DATA_MAX                1024//一次申请1K升级数据

//cmd handle status
#define FINDMY_CMD_STATUS_NULL              0xFF

//cmd handle status
#define FINDMY_CMD_HANDLE_SUCCESS           0x00
#define FINDMY_CMD_HANDLE_FAIL              0x01

//read sn/uuid/token status
#define READ_SN_CMD_HANDLE_SUCCESS          0x00
#define READ_SN_CMD_HANDLE_FAIL             0x01
#define READ_SN_CMD_HANDLE_NULL             0x02

//findmy产测状态
#define FINDMY_PRODUCT_TEST_DONE            0x00
#define FINDMY_PRODUCT_TEST_BEGIN           0x01
#define FINDMY_PRODUCT_TEST_FAIL            0x02

#define FINDMY_PRODUCT_TEST_DONE_NO_ACTION  0x00
#define FINDMY_PRODUCT_TEST_DONE_POFF       0x01
#define FINDMY_PRODUCT_TEST_DONE_RESET      0x02

//ATT_CHARACTERISTIC_4F860005_943B_49EF_BED4_2F730304427A_01_VALUE_HANDLE
#define FMY_DEBUG_RX_ATT_HANDLE             0x0029

////定义ret\SN\UUID\TOKEN的固定长度
#define RET_SN_UUID_TOKEN_DATA_LEN          1 + 3 + 16 + 3 + 1024 + 3 + 16

//通讯通道
//-----channel_0: pc->dongle
//-----channel_1: dongle->pc
//-----channel_2: pc->usb透传
//-----channel_3~9: 远端升级透传
enum {
    HID_RX_HANDLER_CHANNEL_COMMAND = 0x00 + DONGLE_OTA_VERSION,
    HID_RX_HANDLER_CHANNEL_RESPONSE = 0x10 + DONGLE_OTA_VERSION,
    HID_RX_HANDLER_CHANNEL_USB = 0x20 + DONGLE_OTA_VERSION,
    HID_RX_HANDLER_CHANNEL_REMOTE1 = 0x30 + DONGLE_OTA_VERSION,
    HID_RX_HANDLER_CHANNEL_REMOTE2 = 0x40 + DONGLE_OTA_VERSION,
    HID_RX_HANDLER_CHANNEL_REMOTE3 = 0x50 + DONGLE_OTA_VERSION,
    HID_RX_HANDLER_CHANNEL_REMOTE4 = 0x60 + DONGLE_OTA_VERSION,
    HID_RX_HANDLER_CHANNEL_REMOTE5 = 0x70 + DONGLE_OTA_VERSION,
    HID_RX_HANDLER_CHANNEL_REMOTE6 = 0x80 + DONGLE_OTA_VERSION,
    HID_RX_HANDLER_CHANNEL_REMOTE7 = 0x90 + DONGLE_OTA_VERSION,
    HID_RX_HANDLER_CHANNEL_REMOTE8 = 0xA0 + DONGLE_OTA_VERSION,
};

//产测协议指令
enum {
    //APP_DONGLEBT_EVENT
    APP_CMD_GET_FMY_PRODUCT_FLASH_UUID = 0x51,
    APP_CMD_SET_FMY_PRODUCT_TEST_STATUS,
    APP_CMD_GET_FMY_PRODUCT_INFO,
    APP_CMD_GET_FMY_SN_AND_TOKEN,
    APP_CMD_SET_FMY_SN_AND_TOKEN,
    APP_CMD_TRANS_FMY_UARP_INFO = 0x5A,
    APP_CMD_QUERY_FMY_UARP_DATA,
    APP_CMD_STOP_TRANS_FMY_UARP,
    APP_CMD_CANCEL_TRANS_FMY_UARP,
};

//OTA升级状态
enum {
    APP_OTA_UPDATE_SUCCESS,
    APP_OTA_TRANS_FAILED,
    APP_OTA_UPDATE_FAILED,
};

typedef enum {
    DUAL_OTA_STEP_START = 0,
    DUAL_OTA_STEP_WRITE,
    DUAL_OTA_STEP_VERIFY,
} DUAL_OTA_STEP;

struct file_parameter_t {
    uint16_t file_version;
    uint32_t file_size;
    uint16_t crc;
} __attribute__((packed));

struct file_parameter_t file_parameter;

static uint32_t global_file_offset = 0;
static uint8_t fmy_product_test_begined = 0;

static uint8_t continue_value = 0;
static uint16_t fmy_conn_handle;

static uint8_t FMY_ManufacturerName[64];
static uint8_t FMY_ModelName[64];
static uint8_t fmy_product_data[8];

static uint8_t *ram_buf = NULL;
static uint8_t all_packet;
static uint8_t remain_packet;

static uint8_t *ble_recv_long_buf = NULL;
static uint16_t ota_buff_len = 0;

static u16 crypt_k_value = 0; //用于加解密的K值
static u8 findmy_ble_mac[6] = {0};

extern void doe(u16 k, void *pBuf, u32 lenIn, u32 addr);
extern void fmy_state_idle_set_active(uint8_t active);
extern void tzflash_read_flash_uuid(u8 *uuid_buf);

/*************************************************************************************************/
/*!
 *  \brief      获取findmy的ble mac
 *
 *  \param      [in]
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
void fmy_product_test_add_dev_mac(u8 *data, u8 len)
{
    memcpy(&findmy_ble_mac[0], data, len);
}

/*************************************************************************************************/
/*!
 *  \brief      计算加解密的K值
 *
 *  \param      [in]
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
void fmy_product_test_caculate_k_value(u8 *data, u8 len)
{
    u8 tmp_addr12[12] = {0};

    memcpy(&tmp_addr12[0], data, len);
    memcpy(&tmp_addr12[6], &findmy_ble_mac[0], 6);

    log_info_hexdump(tmp_addr12, 12);

    crypt_k_value = CRC16(tmp_addr12, 12);
    log_info("crypt_k_value: 0x%x", crypt_k_value);
}

/*************************************************************************************************/
/*!
 *  \brief      findmy发送数据给dongle(dongle直接发给pc)
 *
 *  \param      [in]
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
static uint8_t fmy_send_ble_data_to_dongle(u16 channel, u8 *data, u16 len, u8 cmd_type)
{
    u16 calc_crc;

    len = len + 1;//加上cmd_type长度
    u8 send_data_tag[HID_SEND_DATA_TAG_LONG - 2 - 1] = {0x4A, 0x5E, channel, 0x00, len / 256, len % 256, cmd_type};
    len = len - 1;//去除cmd_type长度
    u8 send_data[((len + HID_SEND_DATA_TAG_LONG + 1) / HID_USB_SEND_MAX + 1) * HID_USB_SEND_MAX]; // 包括crc 2bytes
    /* log_info("dongle send data to pc: %d", ((len + HID_SEND_DATA_TAG_LONG - 1) / HID_USB_SEND_MAX + 1) * HID_USB_SEND_MAX); */

    memset(send_data, 0x00, sizeof(send_data));

    memcpy(&send_data, &send_data_tag, HID_SEND_DATA_TAG_LONG - 2 - 1);
    memcpy(&send_data[HID_SEND_DATA_TAG_LONG - 2 - 1], data, len);

    calc_crc = CRC16(&send_data[2], (5 + len)); //crc: config(2)+length(2)+cmd type(1)+payload(len)
    send_data[HID_SEND_DATA_TAG_LONG + len - 2 - 1] = (calc_crc >> 8) & 0xFF;
    send_data[HID_SEND_DATA_TAG_LONG + len - 2] = calc_crc  & 0xFF;

    send_data[HID_SEND_DATA_TAG_LONG + len - 1] = HID_RX_HANDLER_TAIL_TAG;

    //发送数据分包为每包64bytes发包,包含填包
    /* if ((len + HID_SEND_DATA_TAG_LONG) <= HID_USB_SEND_MAX) { */
    /*     log_info("dongle send data to pc: %d", custom_hid_tx_data(0, &send_data[0], HID_USB_SEND_MAX)); */
    /*     put_buf(&send_data[0], HID_USB_SEND_MAX); */
    /* } else { */
    u8 i = (len + HID_SEND_DATA_TAG_LONG) / HID_USB_SEND_MAX;
    i = ((len + HID_SEND_DATA_TAG_LONG) % HID_USB_SEND_MAX) ? (i + 1) : (i);
    for (u8 j = 1; j <= i; j++) {
        log_info("fmy send ble data to dongle %d", j);
        put_buf(&send_data[(j - 1) * 64], HID_USB_SEND_MAX);

        //加密
        if (crypt_k_value) {
            doe(crypt_k_value, &send_data[(j - 1) * 64], HID_USB_SEND_MAX, 0);
        }

        ble_fmy_att_send_data(fmy_conn_handle, FMY_DEBUG_RX_ATT_HANDLE, &send_data[(j - 1) * 64], HID_USB_SEND_MAX, ATT_OP_INDICATE);
    }
    return 0;
    /* } */
}

/*************************************************************************************************/
/*!
 *  \brief      findmy端指令操作结果答复
 *
 *  \param      [in]: 0x00 - success;  1 - failed
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
static void findmy_handle_result_response(u8 cmd_type, u8 result)
{
    u8 byte_number = 0; // cmd_type
    u8 online_device; //payload

    online_device = result;
    byte_number++;

    fmy_send_ble_data_to_dongle(HID_RX_HANDLER_CHANNEL_REMOTE1, &online_device, byte_number, cmd_type);
}

/*************************************************************************************************/
/*!
 *  \brief      findmy端产测状态
 *
 *  \param      [in]: 0x00 - 产测完成; 0x01 - 进入产测; 0x02 - 产测失败
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
uint8_t fmy_product_test_begin(void)
{
    return fmy_product_test_begined;
}

/*************************************************************************************************/
/*!
 *  \brief      findmy端处理0x51指令
 *
 *  \param      [in]void
 *
 *  \return     [flash uuid]
 *
 *  \note       答复flash uuid
 */
/*************************************************************************************************/
static void fmy_handle_cmd0x51_response(void)
{
    uint8_t send_len = 1 + 16;
    uint8_t send_data[send_len];

    send_data[0] = 0x00; //result
    tzflash_read_flash_uuid(&send_data[1]); //flash_uuid

    //log_info("findmy_flash_uuid_response");
    //log_info_hexdump(send_data, send_len);

    fmy_send_ble_data_to_dongle(HID_RX_HANDLER_CHANNEL_REMOTE1, send_data, send_len, APP_CMD_GET_FMY_PRODUCT_FLASH_UUID);
}

/*************************************************************************************************/
/*!
 *  \brief      findmy端处理0x52指令
 *
 *  \param      [in]: 0x00 - 产测完成; 0x01 - 进入产测; 0x02 - 产测失败
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
static void fmy_product_test_done(void *priv)
{
    uint8_t state = (uint8_t)(uintptr_t) priv;

    log_info("findmy product test done action: %d", state);

    if (state == FINDMY_PRODUCT_TEST_DONE_RESET) {
        cpu_reset();
    } else if (state == FINDMY_PRODUCT_TEST_DONE_POFF) {
        dev_post_event_to_user(POWER_EVENT_POWER_SOFTOFF, 0);
    } else {
        fmy_product_test_begined = 0; //退出产测
        fmy_state_idle_set_active(false); // 进入低功耗
    }
}

static void fmy_handle_cmd0x52_response(uint8_t test_flag, uint8_t action_flag)
{
    findmy_handle_result_response(APP_CMD_SET_FMY_PRODUCT_TEST_STATUS, FINDMY_CMD_HANDLE_SUCCESS);

    log_info("test_flag %d action_flag %d", test_flag, action_flag);

    if (test_flag == FINDMY_PRODUCT_TEST_BEGIN) {
        //进入产测
        fmy_product_test_begined = 1;
    } else if (test_flag == FINDMY_PRODUCT_TEST_DONE) {
        //产测完成
        sys_timeout_add((void *)(uintptr_t)action_flag, fmy_product_test_done, 1000);
    } else {
        //产测失败
        fmy_product_test_begined = 0; //退出产测
        fmy_state_idle_set_active(false); // 进入低功耗
    }
}

/*************************************************************************************************/
/*!
 *  \brief      获取findmy端产品信息
 *
 *  \param      [in]
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
void fmy_product_test_set_product_data(const uint8_t *data)
{
    memcpy(fmy_product_data, data, 8);
}

void fmy_product_test_set_mfr_and_model(uint8_t *mfr_name, uint8_t *model_name)
{
    memcpy(FMY_ManufacturerName, mfr_name, 64);
    memcpy(FMY_ModelName, model_name, 64);
}

static void findmy_product_info_response(void)
{
    uint8_t send_len = 64 + 64 + 8 + 3 + 3;
    uint8_t send_data[send_len];

    send_data[0] = 0x08; //product data len
    send_data[1] = 0x01; //product data type
    memcpy(&send_data[2], fmy_product_data, 0x08);
    send_data[10] = 64;
    send_data[11] = 0x02; //mfr data type
    memcpy(&send_data[12], FMY_ManufacturerName, 64);
    send_data[1 + 1 + 8 + 1 + 1 + 64] = 64;
    send_data[1 + 1 + 8 + 1 + 1 + 64 + 1] = 0x03; //model name type
    memcpy(&send_data[1 + 1 + 8 + 1 + 1 + 64 + 1 + 1], FMY_ModelName, 64);

    //log_info("findmy_product_info_response");
    //log_info_hexdump(send_data, send_len);

    fmy_send_ble_data_to_dongle(HID_RX_HANDLER_CHANNEL_REMOTE1, send_data, send_len, APP_CMD_GET_FMY_PRODUCT_INFO);
}

/*************************************************************************************************/
/*!
 *  \brief      findmy端SN和TOKEN数据回复
 *
 *  \param      [in]
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
static void findmy_remain_packet_send(void *priv)
{
    u8 ret;
    u8 first_packet_not_crypt = 0;

    for (; remain_packet <= all_packet; remain_packet++) {
        put_buf(&ram_buf[(remain_packet - 1) * 64], HID_USB_SEND_MAX);
        //加密
        if (crypt_k_value && first_packet_not_crypt) {
            doe(crypt_k_value, &ram_buf[(remain_packet - 1) * 64], HID_USB_SEND_MAX, 0);
        }
        first_packet_not_crypt++;
        ret = ble_fmy_att_send_data(fmy_conn_handle, FMY_DEBUG_RX_ATT_HANDLE, &ram_buf[(remain_packet - 1) * 64], HID_USB_SEND_MAX, ATT_OP_INDICATE);

        printf("remain packet send %d, ret 0x%x", remain_packet, ret);
    }
    my_free(ram_buf);
    ram_buf = NULL;
    all_packet = 0;
    remain_packet = 0;
}

static void findmy_sn_and_token_response(void)
{
    u16 calc_crc;
    u16 channel = HID_RX_HANDLER_CHANNEL_REMOTE1;
    u8 cmd_type = APP_CMD_GET_FMY_SN_AND_TOKEN;

    //RET_SN_UUID_TOKEN_DATA_LEN + 1 //加上cmd_type长度
    u8 send_data_tag[HID_SEND_DATA_TAG_LONG - 2 - 1] = {0x4A, 0x5E, channel, 0x00, (RET_SN_UUID_TOKEN_DATA_LEN + 1) / 256, (RET_SN_UUID_TOKEN_DATA_LEN + 1) % 256, cmd_type};

    ram_buf = my_zalloc(((RET_SN_UUID_TOKEN_DATA_LEN + HID_SEND_DATA_TAG_LONG + 1) / HID_USB_SEND_MAX + 1) * HID_USB_SEND_MAX);

    if (!ram_buf) {
        log_info("read malloc fail!");
        return;
    }

    memcpy(ram_buf, &send_data_tag, HID_SEND_DATA_TAG_LONG - 2 - 1);

    fmna_input_cfg_t ouput_cfg;

    ram_buf[8] = 0x00; //len 16bytes
    ram_buf[9] = 0x10; //len 16bytes
    ram_buf[10] = 0x01; //SN数据type
    ouput_cfg.serial_number = &ram_buf[11]; //预留三字节给len+type
    ram_buf[27] = 0x00; //len 16bytes
    ram_buf[28] = 0x10; //len 16bytes
    ram_buf[29] = 0x02; //uuid数据type
    ouput_cfg.uuid = &ram_buf[30];
    ram_buf[46] = 0x04; //len 1024bytes
    ram_buf[47] = 0x00; //len 1024bytes
    ram_buf[48] = 0x03; //token数据type
    ouput_cfg.token = &ram_buf[49];

    ret_code_t ret = fmna_user_cfg_read(&ouput_cfg);

    ram_buf[HID_SEND_DATA_TAG_LONG + RET_SN_UUID_TOKEN_DATA_LEN - 1] = HID_RX_HANDLER_TAIL_TAG;

    if (ret == FMY_SUCCESS) {
        log_info("send SN uuid token");

        ram_buf[7] = READ_SN_CMD_HANDLE_SUCCESS; //result-读取数据成功
        //计算CRC
        calc_crc = CRC16(&ram_buf[2], (5 + RET_SN_UUID_TOKEN_DATA_LEN)); //crc: config(2)+length(2)+cmd type(1)+payload(len)
        ram_buf[HID_SEND_DATA_TAG_LONG + RET_SN_UUID_TOKEN_DATA_LEN - 2 - 1] = (calc_crc >> 8) & 0xFF;
        ram_buf[HID_SEND_DATA_TAG_LONG + RET_SN_UUID_TOKEN_DATA_LEN - 2] = calc_crc  & 0xFF;

        all_packet = (RET_SN_UUID_TOKEN_DATA_LEN + HID_SEND_DATA_TAG_LONG) / HID_USB_SEND_MAX;
        all_packet = ((RET_SN_UUID_TOKEN_DATA_LEN + HID_SEND_DATA_TAG_LONG) % HID_USB_SEND_MAX) ? (all_packet + 1) : (all_packet);

        for (u8 j = 1; j <= all_packet; j++) {
            log_info("ble send data to dongle %d", j);
            put_buf(&ram_buf[(j - 1) * 64], HID_USB_SEND_MAX);
            //加密
            if (crypt_k_value) {
                doe(crypt_k_value, &ram_buf[(j - 1) * 64], HID_USB_SEND_MAX, 0);
            }
            u8 send_ret = ble_fmy_att_send_data(fmy_conn_handle, FMY_DEBUG_RX_ATT_HANDLE, &ram_buf[(j - 1) * 64], HID_USB_SEND_MAX, ATT_OP_INDICATE);

            if (send_ret != BLE_CMD_RET_SUCESS) {
                log_info("send fial ret: 0x%x", send_ret);
                remain_packet = j;
                sys_timeout_add(NULL, findmy_remain_packet_send, 400);
                break;
            }
        }
    } else {
        log_info("SN uuid token failed: %d", ret);
        findmy_handle_result_response(APP_CMD_GET_FMY_SN_AND_TOKEN, (ret == FMY_ERROR_INVALID_STATE) ? READ_SN_CMD_HANDLE_FAIL : READ_SN_CMD_HANDLE_NULL);
        my_free(ram_buf);
        ram_buf = NULL;
        all_packet = 0;
        remain_packet = 0;
    }
}

/*************************************************************************************************/
/*!
 *  \brief      findmy端SN和TOKEN数据写入
 *
 *  \param      [in]
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
static const char fmy_user_config_path[] = "mnt/sdfile/EXT_RESERVED/FINDMY";//配置区路径(isd_config_rule.c)
static void findmy_write_sn_and_token(void)
{
    uint8_t ret = FMY_SUCCESS;
    fmna_input_cfg_t input_cfg;

    if (1) {
        fmna_user_cfg_set_patch(fmy_user_config_path);
        ret = fmna_user_cfg_open();
        if (ret != FMY_SUCCESS) {
            log_info("open user_cfg fail,%d", ret);
            goto w_end_free;
        }

        //配置区存在,但token为空才写入
        input_cfg.serial_number = &ble_recv_long_buf[10];
        input_cfg.uuid = &ble_recv_long_buf[29];
        input_cfg.token = &ble_recv_long_buf[48];

        log_info("serial_num:");
        log_info_hexdump(input_cfg.serial_number, 16);
        log_info("uuid:");
        log_info_hexdump(input_cfg.uuid, 16);
        log_info("token:");
        log_info_hexdump(input_cfg.token, 1024);

        if (ret == FMY_SUCCESS) {
            //写入完需要判断返回值,确定是否成功
            ret = fmna_user_cfg_write(&input_cfg);
            if (ret == FMY_SUCCESS) {
                log_info("===update fmy_cfg success!");
            }
        }
    }

w_end_free:
    if (ble_recv_long_buf) {
        my_free(ble_recv_long_buf);
        ble_recv_long_buf = NULL;
        log_info("buffer free!!!");
    }

    if (ret == FMY_SUCCESS) {
        log_info("set user_cfg succ");
        findmy_handle_result_response(APP_CMD_SET_FMY_SN_AND_TOKEN, FINDMY_CMD_HANDLE_SUCCESS);
    } else {
        log_info("set user_cfg fail,%d", ret);
        findmy_handle_result_response(APP_CMD_SET_FMY_SN_AND_TOKEN, FINDMY_CMD_HANDLE_FAIL);
    }
}

/*************************************************************************************************/
/*!
 *  \brief      findmy端请求传输uarp文件数据(0x5B)
 *
 *  \param      [in]
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
static void findmy_send_request_data_action(void)
{
    uint8_t send_len = 2 + 4;
    uint8_t send_data[send_len];

    if (file_parameter.file_size > FMY_REQ_OTA_DATA_MAX) {
        ota_buff_len = FMY_REQ_OTA_DATA_MAX;
    } else {
        ota_buff_len = file_parameter.file_size;
    }

    send_data[0] = (ota_buff_len >> 8) & 0xFF;
    send_data[1] = ota_buff_len & 0xFF;

    send_data[2] = (global_file_offset >> 24) & 0xFF;
    send_data[3] = (global_file_offset >> 16) & 0xFF;
    send_data[4] = (global_file_offset >> 8) & 0xFF;
    send_data[5] = global_file_offset & 0xFF;

    if (file_parameter.file_size > FMY_REQ_OTA_DATA_MAX) {
        global_file_offset += FMY_REQ_OTA_DATA_MAX;
    }

    log_info("out_buff_len %d file offset 0x%x", ota_buff_len, global_file_offset);

    fmy_send_ble_data_to_dongle(HID_RX_HANDLER_CHANNEL_REMOTE1, send_data, send_len, APP_CMD_QUERY_FMY_UARP_DATA);
}

/*************************************************************************************************/
/*!
 *  \brief      findmy端抛消息处理
 *
 *  \param      [in]
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
void fmy_product_test_event_to_user(u8 event, u32 value)
{
    struct sys_event *e = event_pool_alloc();
    if (e == NULL) {
        log_info("Memory allocation failed for sys_event");
        return;
    }
    e->type = SYS_DEVICE_EVENT;
    e->arg  = (void *)DEVICE_EVENT_FROM_FMY_PRODUCT_TEST;
    e->u.dev.event = event;
    e->u.dev.value = value;
    main_application_operation_event(NULL, e);
}

/*************************************************************************************************/
/*!
 *  \brief      OTA失败退出(第三方协议升级)
 *
 *  \param      [in]
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
static void fmy_dual_ota_exit(uint8_t cmd, uint8_t result)
{
    /* 通知上位机退出升级 */
    fmy_product_test_event_to_user(cmd, result);
}


/*************************************************************************************************/
/*!
 *  \brief      OTA初始化(第三方协议升级)
 *
 *  \param      [in]
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
static int fmy_dual_ota_update_init(u32 file_size, u32 file_crc, u32 pkt_len)
{
    log_info("%s[size:%d crc:0x%x ptk_len:%d]", __func__, file_size, file_crc, pkt_len);

    int ret = 0;
    ret = dual_bank_passive_update_init(file_crc, file_size, pkt_len, NULL);
    if (ret == 0) {
        ret = dual_bank_update_allow_check(file_size);
        if (ret == 0) {
            /* Send file trans cmd for request data */
            findmy_send_request_data_action();
        }
    }
    log_debug("%s[ret:%d]", __func__, ret);
    if (ret) {
        /* 无法升级 */
        fmy_dual_ota_exit(APP_CMD_TRANS_FMY_UARP_INFO, FINDMY_CMD_HANDLE_FAIL);
        return -3;
    }
    return ret;
}

/*************************************************************************************************/
/*!
 *  \brief      OTA写入数据回调(第三方协议升级)
 *
 *  \param      [in]
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
static int fmy_dual_ota_write_cb(void *priv)
{
    int ret = (int)priv;
    if (ret) {
        log_info("%s -> fail, ret %d", __func__, ret);
        fmy_dual_ota_exit(APP_CMD_STOP_TRANS_FMY_UARP, APP_OTA_UPDATE_FAILED);
        return -1;
    } else {
        log_info("%s -> success", __func__);
        if (ble_recv_long_buf) {
            my_free(ble_recv_long_buf);
            ble_recv_long_buf = NULL;
            log_info("buffer free!!!");
        }
        file_parameter.file_size -= ota_buff_len;
        if (file_parameter.file_size == 0) {
            fmy_product_test_event_to_user(APP_CMD_STOP_TRANS_FMY_UARP, FINDMY_CMD_STATUS_NULL);
        } else {
            /* 通知上位机发送下一组数据 */
            findmy_send_request_data_action();
        }
        return 0;
    }
}

/*************************************************************************************************/
/*!
 *  \brief      OTA升级boot回调(第三方协议升级)
 *
 *  \param      [in]
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
static int fmy_dual_ota_boot_info_cb(int err)
{
    /* 开启flash写保护 */
    flash_code_set_protect();

    if (err == 0) {
        log_info(">>> OTA success");
        /* 通知上位机*/
        fmy_dual_ota_exit(APP_CMD_STOP_TRANS_FMY_UARP, APP_OTA_UPDATE_SUCCESS);
    } else {
        log_info(">>> OTA failed");
        fmy_dual_ota_exit(APP_CMD_STOP_TRANS_FMY_UARP, APP_OTA_UPDATE_FAILED);
    }
    return 0;
}

/*************************************************************************************************/
/*!
 *  \brief      OTA检验回调(第三方协议升级)
 *
 *  \param      [in]
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
static int dual_ota_verify_result(int res)            //1:success 0:fail
{
    log_info("%s[res:%d %s]", __func__, res, res ? "success" : "fail");
    if (res) {
        /* 校验成功 */
        dual_bank_update_burn_boot_info(fmy_dual_ota_boot_info_cb);
    } else {
        /* 校验失败 */
        fmy_dual_ota_exit(APP_CMD_STOP_TRANS_FMY_UARP, APP_OTA_UPDATE_FAILED);
    }
    return 0;
}

/*************************************************************************************************/
/*!
 *  \brief      findmy端处理升级流程(第三方协议升级)
 *
 *  \param      [in]
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
int fmy_dual_ota_update_deal(u8 step) //升级流程处理
{
    int ret = 0;
    log_info("%s[step:%d]", __func__, step);
    switch (step) {
    case DUAL_OTA_STEP_START:
        /* 解锁flash写保护 */
        flash_code_set_unprotect();
        ret = fmy_dual_ota_update_init(file_parameter.file_size, file_parameter.crc, FMY_REQ_OTA_DATA_MAX);
        break;

    case DUAL_OTA_STEP_WRITE:
        ret = dual_bank_update_write(&ble_recv_long_buf[15], ota_buff_len, fmy_dual_ota_write_cb);
        break;

    case DUAL_OTA_STEP_VERIFY:
        dual_bank_update_verify(NULL, NULL, dual_ota_verify_result);
        break;
    }
    return ret;
}

/*************************************************************************************************/
/*!
 *  \brief      findmy端解析传输uarp文件信息(0x5A)
 *
 *  \param      [in]
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
static void findmy_trans_bin_info(uint8_t *data)
{
    file_parameter.file_version = (data[0] << 8) | (data[1]);

    file_parameter.file_size = ((uint32_t)data[2] << 24) |
                               ((uint32_t)data[3] << 16) |
                               ((uint32_t)data[4] << 8)  |
                               ((uint32_t)data[5]);

    file_parameter.crc = (data[6] << 8) | (data[7]);

    log_info("file_size %d crc 0x%x", file_parameter.file_size, file_parameter.crc);
    //log_info(">>> file version %s ", bt_hex(file_parameter.file_version, 8));

    findmy_handle_result_response(APP_CMD_TRANS_FMY_UARP_INFO, FINDMY_CMD_HANDLE_SUCCESS);

    fmy_dual_ota_update_deal(DUAL_OTA_STEP_START);
}

/*************************************************************************************************/
/*!
 *  \brief      findmy端OTA指令处理
 *
 *  \param      [in]
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
void fmy_product_test_ota_handler(uint8_t ota_cmd, uint32_t status)
{
    if (status != FINDMY_CMD_STATUS_NULL) {
        findmy_handle_result_response(ota_cmd, status);
        if (status == APP_OTA_UPDATE_FAILED) {
            dual_bank_passive_update_exit(NULL);
        }
        return;
    }

    switch (ota_cmd) {
    case APP_CMD_QUERY_FMY_UARP_DATA:
        fmy_dual_ota_update_deal(DUAL_OTA_STEP_WRITE);
        break;
    case APP_CMD_STOP_TRANS_FMY_UARP:
        fmy_dual_ota_update_deal(DUAL_OTA_STEP_VERIFY);
        break;
    case APP_CMD_CANCEL_TRANS_FMY_UARP:
        if (ble_recv_long_buf) {
            my_free(ble_recv_long_buf);
            ble_recv_long_buf = NULL;
            log_info("buffer free!!!");
        }
        dual_bank_passive_update_exit(NULL);
        findmy_handle_result_response(APP_CMD_CANCEL_TRANS_FMY_UARP, FINDMY_CMD_HANDLE_SUCCESS);
        break;

    default:
        break;
    }
}

/*************************************************************************************************/
/*!
 *  \brief      findmy端处理协议指令
 *
 *  \param      [in]
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
void fmy_product_test_protocol_cmd_handler(u8 *data, u16 len)
{
    u32 packet_length = data[4] * 256 + data[5] - 1;//buf_total[4] * 256 + buf_total[5] - 1;
    log_info("packet_length: %d", packet_length);

    switch (data[6]) {
    case APP_CMD_GET_FMY_PRODUCT_FLASH_UUID:
        log_info("APP_CMD_GET_FMY_PRODUCT_FLASH_UUID");
        fmy_handle_cmd0x51_response();
        break;
    // 4a 5e 00 00 00 02 52 xx(0x00/01/02) crc crc bd //设置findmy产测状态
    case APP_CMD_SET_FMY_PRODUCT_TEST_STATUS:
        log_info("APP_CMD_SET_FMY_PRODUCT_TEST_STATUS");
        fmy_handle_cmd0x52_response(data[7], data[8]);
        break;

    case APP_CMD_GET_FMY_PRODUCT_INFO:
        log_info("APP_CMD_GET_FMY_PRODUCT_INFO");
        findmy_product_info_response();
        break;

    case APP_CMD_GET_FMY_SN_AND_TOKEN:
        log_info("APP_CMD_GET_FMY_SN_AND_TOKEN");
        findmy_sn_and_token_response();
        break;

    case APP_CMD_SET_FMY_SN_AND_TOKEN:
        log_info("APP_CMD_SET_FMY_SN_AND_TOKEN");
        findmy_write_sn_and_token();
        break;

    case APP_CMD_TRANS_FMY_UARP_INFO:
        findmy_trans_bin_info(&data[7]);
        break;

    case APP_CMD_QUERY_FMY_UARP_DATA:
    case APP_CMD_STOP_TRANS_FMY_UARP:
    case APP_CMD_CANCEL_TRANS_FMY_UARP:
        log_info("fmy product test ota:");
        //避免bin文件传输过程中的最后一包小数据丢失
        if ((data[6] == APP_CMD_QUERY_FMY_UARP_DATA) && (packet_length == (len - HID_SEND_DATA_TAG_LONG))) {
            log_info("ota last malloc again");
            if (ble_recv_long_buf) {
                my_free(ble_recv_long_buf);
                ble_recv_long_buf = NULL;
            }
            ble_recv_long_buf = my_zalloc(len);
            if (!ble_recv_long_buf) {
                log_info("error no buffer len %d!!!!", len);
                return;
            }
            memcpy(&ble_recv_long_buf[0], data, len);
        }
        fmy_product_test_event_to_user(data[6], FINDMY_CMD_STATUS_NULL);
        break;

    default:
        break;
    }
}

/*************************************************************************************************/
/*!
 *  \brief      findmy接收dongle端数据(接收蓝牙数据流)
 *
 *  \param      [in]
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
void fmy_product_test_rx_handler(uint16_t conn_handle, uint8_t *data, uint16_t length)
{
    uint16_t crc_value;
    uint16_t cal_crc;
    u8 crc_bytes[2];

    static u8 receive_continue = 0;
    static u16 remain_buf_number = 0;
    u16 total_length;

    //进行解密
    if (crypt_k_value) {
        doe(crypt_k_value, data, length, 0);
    }

    log_info("fmy recv dongle ble data: %d", length);
    log_info_hexdump(data, length);

    if (receive_continue) {
        /* putchar('K'); */
        /* put_buf(data, 16); */
        memcpy(&ble_recv_long_buf[remain_buf_number], data, length);
        /* usb_data_send_ext(buf, HID_USB_SEND_MAX); */
        printf("rec continue %d remain_buf_number %d", receive_continue, remain_buf_number);
        receive_continue--;
        remain_buf_number += length;

        if (receive_continue) {
            return;
        } else {
            remain_buf_number = 0;
            /* CRC Verification */
            log_info("data: %d", (ble_recv_long_buf[4] * 256 + ble_recv_long_buf[5] + HID_SEND_DATA_TAG_LONG - 1));
            //log_info_hexdump(ble_recv_long_buf, (ble_recv_long_buf[4] * 256 + ble_recv_long_buf[5] + HID_SEND_DATA_TAG_LONG - 1));
            memcpy(crc_bytes, (&data[length - 1 - 2]), 2);
            crc_value = (crc_bytes[0] << 8) | (crc_bytes[1]);
            cal_crc = CRC16((&ble_recv_long_buf[2]), (4 + ble_recv_long_buf[4] * 256 + ble_recv_long_buf[5]));
            if (crc_value != cal_crc) {
                log_error("CRC verification failed, crc_value: 0x%x cal_crc 0x%x", crc_value, cal_crc);
                return;
            }
            goto display_data;
        }
    }

    /* The minimum length needs to contain Head flag, Config, Length, Cmd type, Crc, End flag  */
    if (length < HID_SEND_DATA_TAG_LONG) {
        log_error("Packets too short to parse!!");
        return;
    }

    //头标识是否正确
    if (HID_RX_HANDLER_HEND_TAG != (data[0] * 256 + data[1])) {
        log_error("!!!head flag is wrong!!!");;
        return;
    }

    //协议版本v0.0
    if (DONGLE_OTA_VERSION != (data[2] % 16)) {
        putchar('X');
        return;
    }

    if ((data[4] * 256 + data[5] - 1) > (length - HID_SEND_DATA_TAG_LONG)) {
        receive_continue = (data[4] * 256 + data[5] + HID_SEND_DATA_TAG_LONG - 1) / length;
        receive_continue = ((data[4] * 256 + data[5] + HID_SEND_DATA_TAG_LONG - 1) % length) ? (receive_continue + 1) : (receive_continue);
        total_length = (data[4] * 256 + data[5] + HID_SEND_DATA_TAG_LONG - 1);
        log_info("continue to receive!! %d, total len %d", receive_continue, total_length);
        continue_value = receive_continue;

        /* put_buf(data, 64); */
        /* usb_data_send_ext(data, HID_USB_SEND_MAX); */
        if (ble_recv_long_buf) {
            my_free(ble_recv_long_buf);
            ble_recv_long_buf = NULL;
        }

        ble_recv_long_buf = my_zalloc(data[4] * 256 + data[5] - 1 + HID_SEND_DATA_TAG_LONG);
        if (!ble_recv_long_buf) {
            log_info("error no buffer!!!!");
            return;
        }
        memcpy(&ble_recv_long_buf[0], data, length);
        receive_continue--;
        remain_buf_number += length;
        return;
    } else {
        if (HID_RX_HANDLER_TAIL_TAG != data[HID_SEND_DATA_TAG_LONG + data[4] * 256 + data[5] - 2]) {
            putchar('E');//尾标识是否正确
            return;
        }

        /* CRC Verification */
        memcpy(crc_bytes, (&data[HID_SEND_DATA_TAG_LONG + data[4] * 256 + data[5] - 2 - 2]), 2);
        crc_value = (crc_bytes[0] << 8) | (crc_bytes[1]);
        cal_crc = CRC16((&data[2]), (4 + data[5]));
        if (crc_value != cal_crc) {
            log_error("CRC verification failed, crc_value: 0x%x cal_crc 0x%x", crc_value, cal_crc);
            return;
        }

        /* put_buf(data, 64); */
        log_info("receive!! %d", data[2]);

        receive_continue = 0;
        continue_value = 0;
    }

    fmy_conn_handle = conn_handle; //配置连接handle

display_data:
    if (continue_value) {
        fmy_product_test_protocol_cmd_handler(ble_recv_long_buf, total_length);
    } else {
        fmy_product_test_protocol_cmd_handler(data, length);
    }
}


#endif
