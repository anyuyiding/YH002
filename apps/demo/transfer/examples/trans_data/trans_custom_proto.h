// 杰里自定义帧协议 (BLE 从机侧)
// 帧格式: | 4A | 4C | CH | 00 | LEN_H | LEN_L | CMD | DATA... | ED |
//   CH:   0x00 设备->APP 主动上报   0x10 设备->APP 查询应答   0x20 APP->设备 下行
//   LEN:  大端, len = 数据区长度 + 1 (含CMD字节)
//   单包: 64 字节 (ATT_LOCAL_MTU_SIZE(67) - 3), 超长帧按64字节分包, 接收端自动重组

#ifndef _TRANS_CUSTOM_PROTO_H
#define _TRANS_CUSTOM_PROTO_H

#include "typedef.h"

#define PROTO_HEAD_TAG              0x4A4C  /* 帧头特征码 */
#define PROTO_TAIL_TAG              0xED    /* 帧尾特征码 */
#define PROTO_HEAD_LEN              8       /* 不含data的包头长度 */
#define PROTO_SEND_PACKET_MAX       64      /* 单包字节数 = MTU - 3 */

/* 通道 */
enum {
    PROTO_CH_UP_ACTIVE  = 0x00,     /* 设备->APP 主动上报 */
    PROTO_CH_UP_ANSWER  = 0x10,     /* 设备->APP 查询应答 */
    PROTO_CH_DOWN       = 0x20,     /* APP->设备 下行 */
};

/* 命令字 */
enum {
    APP_CMD_STATUS      = 0x01,     /* 链接状态: 1B  0=未连接 1=已连接 */
    APP_CMD_BATTERY     = 0x02,     /* 电量:     1B  10/20/.../100 */
    APP_CMD_MAC         = 0x03,     /* MAC地址:  6B  高字节在前 */
    APP_CMD_TARE        = 0x04,     /* APP->设备: 去皮 */
    APP_CMD_CALIB_START = 0x05,     /* APP->设备: 启动称重从机进入标定模式 */
    APP_CMD_CALIB_EXIT  = 0x06,     /* APP->设备: 结束称重从机退出标定模式 */
    APP_CMD_ALL_INFO    = 0x07,     /* 组合信息: CID+BID+PID+状态+电量+MAC */
    APP_CMD_AUTH        = 0x08,     /* 连接认证: DATA=密钥字符串, 应答1B 0=失败 1=成功 */
    APP_CMD_WEIGH_POS   = 0x05,     /* 设备->APP: 称重数据-正重量 */
    APP_CMD_WEIGH_NEG   = 0x06,     /* 设备->APP: 称重数据-负重量 */
    APP_CMD_COUNTDOWN   = 0x0A,     /* 设备->APP: 开始倒计时 */
    APP_CMD_WEIGH_START = 0x0B,     /* 设备->APP: 药盒按键发起称重 */
    APP_CMD_QUERY       = 0x7F,     /* APP->设备 查询: 1B 查询对象 */
};

/* 认证结果 */
enum {
    AUTH_RESULT_FAIL    = 0x00,
    AUTH_RESULT_OK      = 0x01,
};

/* 连接认证超时(ms), 超时未认证则断开 */
#define PROTO_AUTH_TIMEOUT_MS        10000

/* 查询对象 */
enum {
    QUERY_STATUS  = 0x01,
    QUERY_BATTERY = 0x02,
    QUERY_MAC     = 0x03,
};

void trans_custom_proto_set_conn_handle(u16 handle);
void trans_custom_proto_set_battery_getter(u8 (*getter)(void));
void trans_custom_proto_set_disconnect_cb(void (*cb)(void));  /* 认证失败/超时时断开连接的回调 */
void trans_custom_proto_set_auth_ok_cb(void (*cb)(void));     /* 密钥认证成功回调(用于取消自动关机等) */
u8   trans_custom_proto_is_authenticated(void);                /* 查询当前是否已通过认证 */
void trans_custom_proto_reset_auth(void);                      /* 重置认证状态(断开时调用) */
void trans_custom_proto_rx_handler(u8 *buf, u16 len);            /* 接收解析入口(ae01 write回调) */
void trans_custom_proto_report_status(u8 connected);             /* 主动上报链接状态 */
void trans_custom_proto_report_battery(u8 percent);              /* 主动上报电量 */
void trans_custom_proto_report_all_info(void);                  /* 主动上报组合信息(状态+电量+MAC) */
void trans_custom_proto_report_weight(u16 weight, u8 state);     /* 主动上报称重数据(0.1g, 高字节在前; state: 0正/1负/2超载) */
void trans_custom_proto_report_countdown(u16 param);             /* 主动上报开始倒计时(命令位0x0A, param按实际填, 无参数填0xFFFF) */
void trans_custom_proto_report_weigh_start(void);                /* 主动上报药盒按键发起称重(命令位0x0B) */

#endif
