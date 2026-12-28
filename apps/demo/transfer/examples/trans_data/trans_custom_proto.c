// 杰里自定义帧协议 (BLE 从机侧) 收发实现
// 挂接说明:
//  接收: 在 trans_att_write_callback 的 ATT_CHARACTERISTIC_ae01_01_VALUE_HANDLE case 中调用 trans_custom_proto_rx_handler
//  发送: 走 ae02(0x000c) Notify, 组帧后按64字节分包

#include "includes.h"
#include "app_config.h"
#include "gatt_common/le_gatt_common.h"
#include "ble_trans_profile.h"
#include "trans_custom_proto.h"
#include "led_dp_ctrl.h"
#include "scale_uart/scale_uart.h"

extern const u8 *bt_get_mac_addr(void);

#if (CONFIG_APP_LE_TRANS)
#define LOG_TAG_CONST       CUSTOM_PROTO
#define LOG_TAG             "[CUSTOM_PROTO]"
#define LOG_ERROR_ENABLE
#define LOG_INFO_ENABLE
#define LOG_DUMP_ENABLE
#include "log.h"

static u16 proto_con_handle;
static u8  (*proto_battery_getter)(void);       /* 查询电量时的读取回调(由app注册) */
static void (*proto_disconnect_cb)(void);       /* 认证失败/超时时断开连接的回调(由app注册) */
static void (*proto_auth_ok_cb)(void);          /* 密钥认证成功回调(由app注册, 用于取消自动关机) */
static u8  proto_last_battery = 100;            /* 最近一次电量值 */
static u8  proto_authenticated = 0;             /* 连接认证状态: 0=未认证 1=已通过 */
static u32 proto_auth_timer = 0;                /* 认证超时定时器ID */
static u32 proto_auth_answer_timer = 0;         /* 认证应答延迟发送定时器ID */
static u32 proto_disconnect_timer = 0;          /* 认证失败后延迟断开定时器ID */
static u8  proto_auth_result_pending = 0;       /* 待发送的认证结果 */

/* 密钥拼接缓冲: BLE默认MTU单次最多20字节, 密钥37字节需跨包累加 */
static u8  proto_key_buf[64];
static u16 proto_key_len = 0;

/* 连接密钥: APP连接后必须发送该密钥才能正常通信, 错误则断开 */
#define PROTO_SECRET_KEY        "b1369d439d1689081aa222afc8393na785e5a"
#define PROTO_SECRET_KEY_LEN    (sizeof(PROTO_SECRET_KEY) - 1)  /* 不含结束符 */

static u8  proto_rx_buf[PROTO_SEND_PACKET_MAX * 8]; /* 重组缓冲, 最大8包 */
static u8  proto_rx_continue;                       /* 还需续收的包数 */
static u8  proto_rx_total_pack;                     /* 整帧总包数 */
static u16 proto_rx_total_len;                      /* 整帧总长度 */
static u8  proto_rx_channel;                        /* 当前帧通道 */

/* 前置声明: proto_auth_answer_cb 中需要调用 */
static int proto_send_frame(u8 channel, u8 cmd, u8 *data, u16 data_len);
static void proto_disconnect_timer_cb(void *priv);

/* 认证超时回调: 连接后规定时间内未发送正确密钥, 主动断开 */
static void proto_auth_timeout_cb(void *priv)
{
    proto_auth_timer = 0;
    if (!proto_authenticated) {
        log_info("proto DISCONNECT reason=auth_timeout\n");
        if (proto_disconnect_cb) {
            proto_disconnect_cb();
        }
    }
}

/* 认证应答延迟发送回调: 退出write回调后再发送Notify, 避免BLE栈状态异常 */
static void proto_auth_answer_cb(void *priv)
{
    proto_auth_answer_timer = 0;
    proto_send_frame(PROTO_CH_UP_ANSWER, APP_CMD_AUTH, &proto_auth_result_pending, 1);
    if (proto_auth_result_pending == AUTH_RESULT_OK) {
        /* 认证成功: 灭灯 + 主动上报一次完整信息(状态+电量+MAC) */
        led_dp_off();
        log_info("proto auth OK, report all info\n");
        trans_custom_proto_report_all_info();
        /* 通知app认证成功(取消未连接自动关机定时器) */
        if (proto_auth_ok_cb) {
            proto_auth_ok_cb();
        }
    } else {
        /* 密钥错误: 延迟300ms再断开, 确保失败应答帧已送达APP */
        log_info("proto auth FAIL, schedule disconnect in 300ms\n");
        if (proto_disconnect_timer) {
            sys_timeout_del(proto_disconnect_timer);
        }
        proto_disconnect_timer = sys_timeout_add(NULL, proto_disconnect_timer_cb, 300);
    }
}

/* 认证失败后延迟断开回调 */
static void proto_disconnect_timer_cb(void *priv)
{
    proto_disconnect_timer = 0;
    log_info("proto DISCONNECT reason=auth_fail\n");
    if (proto_disconnect_cb) {
        proto_disconnect_cb();
    }
}

void trans_custom_proto_set_conn_handle(u16 handle)
{
    proto_con_handle = handle;
    if (handle == 0) {
        /* 断开连接时重置认证状态并取消所有定时器 */
        proto_authenticated = 0;
        proto_key_len = 0;
        if (proto_auth_timer) {
            sys_timeout_del(proto_auth_timer);
            proto_auth_timer = 0;
        }
        if (proto_auth_answer_timer) {
            sys_timeout_del(proto_auth_answer_timer);
            proto_auth_answer_timer = 0;
        }
        if (proto_disconnect_timer) {
            sys_timeout_del(proto_disconnect_timer);
            proto_disconnect_timer = 0;
        }
    } else {
        /* 新连接建立: 重置认证状态并启动超时定时器 */
        proto_authenticated = 0;
        proto_key_len = 0;
        if (proto_auth_timer) {
            sys_timeout_del(proto_auth_timer);
        }
        proto_auth_timer = sys_timeout_add(NULL, proto_auth_timeout_cb, PROTO_AUTH_TIMEOUT_MS);
    }
}

void trans_custom_proto_set_battery_getter(u8 (*getter)(void))
{
    proto_battery_getter = getter;
}

void trans_custom_proto_set_disconnect_cb(void (*cb)(void))
{
    proto_disconnect_cb = cb;
}

void trans_custom_proto_set_auth_ok_cb(void (*cb)(void))
{
    proto_auth_ok_cb = cb;
}

u8 trans_custom_proto_is_authenticated(void)
{
    return proto_authenticated;
}

void trans_custom_proto_reset_auth(void)
{
    proto_authenticated = 0;
    proto_key_len = 0;
    /* 清理应答定时器 */
    if (proto_auth_answer_timer) {
        sys_timeout_del(proto_auth_answer_timer);
        proto_auth_answer_timer = 0;
    }
    /* 清理断开定时器 */
    if (proto_disconnect_timer) {
        sys_timeout_del(proto_disconnect_timer);
        proto_disconnect_timer = 0;
    }
    /* 重新启动认证超时定时器 */
    if (proto_auth_timer) {
        sys_timeout_del(proto_auth_timer);
    }
    if (proto_con_handle) {
        proto_auth_timer = sys_timeout_add(NULL, proto_auth_timeout_cb, PROTO_AUTH_TIMEOUT_MS);
    }
}

/* 底层发送单包(len<=MTU-3) */
static int proto_send_packet(u8 *buf, u16 len)
{
    if (!proto_con_handle) {
        log_error("proto send fail, no conn\n");
        return -1;
    }
    if (ble_comm_att_check_send(proto_con_handle, len)
        && ble_gatt_server_characteristic_ccc_get(proto_con_handle,
            ATT_CHARACTERISTIC_ae02_01_CLIENT_CONFIGURATION_HANDLE)) {
        return ble_comm_att_send_data(proto_con_handle,
            ATT_CHARACTERISTIC_ae02_01_VALUE_HANDLE, buf, len, ATT_OP_AUTO_READ_CCC);
    }
    log_error("proto send fail, no space/ccc\n");
    return -1;
}

/* 组帧并分包发送 */
static int proto_send_frame(u8 channel, u8 cmd, u8 *data, u16 data_len)
{
    u16 total = data_len + PROTO_HEAD_LEN;  /* 包头8 + data + 帧尾1 */
    static u8 frame[PROTO_SEND_PACKET_MAX * 8]; /* 512B局部数组易栈溢出,改用static */
    u16 len_field = data_len + 1;           /* 长度字段含CMD字节 */
    u16 i;

    if (total > sizeof(frame)) {
        log_error("proto frame too long: %d\n", total);
        return -1;
    }
    frame[0] = PROTO_HEAD_TAG >> 8;
    frame[1] = PROTO_HEAD_TAG & 0xff;
    frame[2] = channel;
    frame[3] = 0x00;
    frame[4] = len_field >> 8;
    frame[5] = len_field & 0xff;
    frame[6] = cmd;
    if (data_len) {
        memcpy(&frame[7], data, data_len);
    }
    frame[7 + data_len] = PROTO_TAIL_TAG;

    log_info("proto tx frame(%d):", total);
    log_info_hexdump(frame, total);

    for (i = 0; i < total; i += PROTO_SEND_PACKET_MAX) {
        u8 pkt[PROTO_SEND_PACKET_MAX];
        u16 chunk = (total - i) > PROTO_SEND_PACKET_MAX ? PROTO_SEND_PACKET_MAX : (total - i);
        memset(pkt, 0, sizeof(pkt));
        memcpy(pkt, &frame[i], chunk);
        if (proto_send_packet(pkt, chunk)) {   /* 只发实际长度,不补0到64 */
            return -1;
        }
    }
    return 0;
}

/* 主动上报: 链接状态 0=未连接 1=已连接 */
void trans_custom_proto_report_status(u8 connected)
{
    proto_send_frame(PROTO_CH_UP_ACTIVE, APP_CMD_STATUS, &connected, 1);
}

/* 主动上报: 电量 10/20/.../100 */
void trans_custom_proto_report_battery(u8 percent)
{
    if (percent > 100) {
        percent = 100;
    }
    proto_last_battery = percent;
    proto_send_frame(PROTO_CH_UP_ACTIVE, APP_CMD_BATTERY, &percent, 1);
}

/* 组上报数据区: CID(2B) + BID(2B) + 连接状态(1B) + 电量(1B) + 数值(2B,高字节在前) + MAC(6B) */
static void proto_build_report_info(u8 *info, u16 value)
{
    u8 battery = proto_last_battery;
    const u8 *mac = bt_get_mac_addr();

    if (proto_battery_getter) {
        battery = proto_battery_getter();
    }
    if (battery > 100) {
        battery = 100;
    }
    proto_last_battery = battery;

    /* CID 0x22B8 大端 */
    info[0] = 0x22;
    info[1] = 0xB8;
    /* BID 0x0008 */
    info[2] = 0x00;
    info[3] = 0x08;
    /* 连接状态 */
    info[4] = 1;
    /* 电量 */
    info[5] = battery;
    /* 数值, 高字节在前 */
    info[6] = value >> 8;
    info[7] = value & 0xFF;
    /* MAC地址 */
    for (int i = 0; i < 6; i++) {
        info[8 + i] = mac[i];
    }
}

/* 主动上报: 称重数据
   数据区: CID(2B) + BID(2B) + 连接状态(1B) + 电量(1B) + 重量(2B, 高字节在前) + MAC(6B)
   重量单位为 0.1g, 例如 0x01F4 = 50.0g
   命令位: 0x05 正重量, 0x06 负重量
   state: 0 正重量 / 1 负重量 / 2 超载 */
void trans_custom_proto_report_weight(u16 weight, u8 state)
{
    u8 info[14];
    u8 cmd = (state == 1) ? APP_CMD_WEIGH_NEG : APP_CMD_WEIGH_POS;

    /* 未认证/未连接时不主动上报 */
    if (!proto_authenticated || !proto_con_handle) {
        return;
    }

    proto_build_report_info(info, weight);
    proto_send_frame(PROTO_CH_UP_ACTIVE, cmd, info, sizeof(info));
}

/* 主动上报: 开始倒计时 (命令位 0x0A)
   数据区同称重上报, 第 7~8 字节按实际数据填, 无参数填 0xFFFF */
void trans_custom_proto_report_countdown(u16 param)
{
    u8 info[14];

    /* 未认证/未连接时不主动上报 */
    if (!proto_authenticated || !proto_con_handle) {
        return;
    }

    proto_build_report_info(info, param);
    proto_send_frame(PROTO_CH_UP_ACTIVE, APP_CMD_COUNTDOWN, info, sizeof(info));
}

/* 主动上报: 药盒按键发起称重 (命令位 0x0B)
   数据区同称重上报, 第 7~8 字节填 0xFFFF */
void trans_custom_proto_report_weigh_start(void)
{
    u8 info[14];

    /* 未认证/未连接时不主动上报 */
    if (!proto_authenticated || !proto_con_handle) {
        return;
    }

    log_info("proto report weigh start\n");
    proto_build_report_info(info, 0xFFFF);
    proto_send_frame(PROTO_CH_UP_ACTIVE, APP_CMD_WEIGH_START, info, sizeof(info));
}

/* 称重相关命令: 去皮 / 进入标定 / 退出标定 */
static void proto_handle_scale_cmd(u8 cmd)
{
    switch (cmd) {
    case APP_CMD_TARE:
        log_info("proto cmd: tare\n");
        scale_uart_send_tare_cmd();
        break;
    case APP_CMD_CALIB_START:
        log_info("proto cmd: calib start\n");
        scale_uart_send_calib_cmd();
        break;
    case APP_CMD_CALIB_EXIT:
        log_info("proto cmd: calib exit\n");
        scale_uart_send_calib_exit_cmd();
        break;
    default:
        break;
    }
}

/* 主动上报: 组合信息 (参考广播数据格式)
   数据区: CID(2B) + BID(2B) + PID(2B) + 状态(1B) + 电量(1B) + MAC(6B,异或0xAD) */
void trans_custom_proto_report_all_info(void)
{
    /* 未通过连接认证前, 不上报包含MAC等信息的组合数据 */
    if (!proto_authenticated) {
        log_info("proto report_all_info skip: not authenticated\n");
        return;
    }

    u8 info[14];
    const u8 *mac = bt_get_mac_addr();
    u8 status = proto_con_handle ? 1 : 0;   /* 0=未连接 1=已连接 */
    u8 battery = proto_last_battery;

    if (proto_battery_getter) {
        battery = proto_battery_getter();
    }
    if (battery > 100) {
        battery = 100;
    }

    /* CID 0x22B8 大端 */
    info[0] = 0x22;
    info[1] = 0xB8;
    /* BID 0x0008 */
    info[2] = 0x00;
    info[3] = 0x08;
    
    /* 连接状态 */
    info[4] = status;
    /* 电量 */
    info[5] = battery;
    // 保留扩展位
    info[6] = 0XFF;
    // 保留扩展位
    info[7] = 0XFF;
    /* MAC地址 直接发送,不异或 */
    for (int i = 0; i < 6; i++) {
        info[8 + i] = mac[i];
    }

    log_info("proto report all_info(%d):", sizeof(info));
    log_info_hexdump(info, sizeof(info));
    proto_send_frame(PROTO_CH_UP_ACTIVE, APP_CMD_ALL_INFO, info, sizeof(info));
}

/* 上报MAC地址(应答) */
static void proto_answer_mac(void)
{
    const u8 *mac = bt_get_mac_addr();
    proto_send_frame(PROTO_CH_UP_ANSWER, APP_CMD_MAC, (u8 *)mac, 6);
}

/* 应答APP查询 */
static void proto_answer_query(u8 query)
{
    switch (query) {
    case QUERY_STATUS: {
        u8 st = proto_con_handle ? 1 : 0;
        proto_send_frame(PROTO_CH_UP_ANSWER, APP_CMD_STATUS, &st, 1);
        break;
    }
    case QUERY_BATTERY: {
        u8 percent = proto_last_battery;
        if (proto_battery_getter) {
            percent = proto_battery_getter();
        }
        proto_send_frame(PROTO_CH_UP_ANSWER, APP_CMD_BATTERY, &percent, 1);
        break;
    }
    case QUERY_MAC:
        proto_answer_mac();
        break;
    default:
        break;
    }
}

/* 命令分发: 数据区从 buf[7] 起 (仅已认证后才会走到这里) */
static void proto_dispatch(u8 *buf)
{
    u16 data_len = ((buf[4] << 8) + buf[5]) - 1;
    u8 cmd = buf[6];

    switch (cmd) {
    case APP_CMD_QUERY:
        if (data_len >= 1) {
            proto_answer_query(buf[7]);
        }
        break;
    case APP_CMD_TARE:
    case APP_CMD_CALIB_START:
    case APP_CMD_CALIB_EXIT:
        proto_handle_scale_cmd(cmd);
        break;
    default:
        break;
    }
}

/* 接收解析入口: 由 ae01 write 回调调用, 支持多包重组 */
void trans_custom_proto_rx_handler(u8 *buf, u16 len)
{
    /* 未认证时: 将收到的原始数据累加到密钥缓冲, 支持跨包拼接(默认MTU单包仅20字节) */
    if (!proto_authenticated) {
        u8 result = AUTH_RESULT_FAIL;
        u8 need_answer = 0;
        u16 trimmed_len = len;
        /* 去除本包末尾的换行/回车/空格等空白字符 */
        while (trimmed_len > 0) {
            u8 c = buf[trimmed_len - 1];
            if (c == '\r' || c == '\n' || c == ' ' || c == '\t' || c == 0) {
                trimmed_len--;
            } else {
                break;
            }
        }

        /* 累加到密钥拼接缓冲 */
        if (trimmed_len > 0 && proto_key_len + trimmed_len <= sizeof(proto_key_buf)) {
            memcpy(&proto_key_buf[proto_key_len], buf, trimmed_len);
            proto_key_len += trimmed_len;
        }

        log_info("proto auth recv(pkt=%d, total=%d): \"%.*s\"\n",
                 trimmed_len, proto_key_len, proto_key_len, proto_key_buf);

        if (proto_key_len < PROTO_SECRET_KEY_LEN) {
            /* 数据不足, 先检查前缀是否匹配 */
            if (memcmp(proto_key_buf, PROTO_SECRET_KEY, proto_key_len) == 0) {
                /* 前缀匹配, 等待后续数据包, 不应答 */
                log_info("proto auth: partial key (%d/%d), waiting for more...\n",
                         proto_key_len, PROTO_SECRET_KEY_LEN);
                return;
            } else {
                /* 前缀不匹配, 密钥错误 */
                log_info("proto auth FAIL: prefix mismatch at %d bytes\n", proto_key_len);
                proto_key_len = 0;
                need_answer = 1;
            }
        } else {
            /* 数据足够, 比对完整密钥 */
            if (memcmp(proto_key_buf, PROTO_SECRET_KEY, PROTO_SECRET_KEY_LEN) == 0) {
                proto_authenticated = 1;
                result = AUTH_RESULT_OK;
                if (proto_auth_timer) {
                    sys_timeout_del(proto_auth_timer);
                    proto_auth_timer = 0;
                }
                log_info("proto auth SUCCESS, connection unlocked\n");
            } else {
                log_info("proto auth FAIL: key mismatch (total=%d)\n", proto_key_len);
            }
            proto_key_len = 0;
            need_answer = 1;
        }

        /* 发送认证应答(成功或失败), 延迟发送避免BLE栈异常 */
        if (need_answer) {
            proto_auth_result_pending = result;
            if (proto_auth_answer_timer) {
                sys_timeout_del(proto_auth_answer_timer);
            }
            proto_auth_answer_timer = sys_timeout_add(NULL, proto_auth_answer_cb, 20);
        }
        return;
    }

    /* 兼容APP短命令帧: 4A 4C 00 CMD FF FE (去皮/启动标定/退出标定) */
    if ((len == 6) && (buf[0] == 0x4A) && (buf[1] == 0x4C) &&
        (buf[4] == 0xFF) && (buf[5] == 0xFE)) {
        log_info("proto short cmd: 0x%02x\n", buf[3]);
        proto_handle_scale_cmd(buf[3]);
        return;
    }

    /* 兼容APP直发从机命令: FF AA CMD CMD FE
       0x05 进入标定 -> 打开PA5供电, 0x06 退出标定 -> 关闭PA5供电 */
    if ((len == 5) && (buf[0] == 0xFF) && (buf[1] == 0xAA) &&
        (buf[4] == 0xFE) && (buf[2] == buf[3])) {
        log_info("proto raw scale cmd: 0x%02x\n", buf[2]);
        proto_handle_scale_cmd(buf[2]);
        return;
    }

    /* 已认证后: 走正常帧解析 */
    if (proto_rx_continue) {
        /* 续收分包 */
        memcpy(&proto_rx_buf[(proto_rx_total_pack - proto_rx_continue) * PROTO_SEND_PACKET_MAX],
               buf, PROTO_SEND_PACKET_MAX);
        if (--proto_rx_continue) {
            return;
        }
        goto check_frame;
    }

    if (PROTO_HEAD_TAG != ((buf[0] << 8) + buf[1])) {
        log_error("proto head err\n");
        return;
    }
    proto_rx_channel = buf[2];

    {
        u16 data_len = (buf[4] << 8) + buf[5];  /* 长度字段含CMD */
        u16 frame_len = PROTO_HEAD_LEN + data_len - 1;
        if (frame_len > PROTO_SEND_PACKET_MAX) {
            /* 多包帧: 先存首包, 等待续收 */
            proto_rx_total_len = frame_len;
            proto_rx_total_pack = (frame_len + PROTO_SEND_PACKET_MAX - 1) / PROTO_SEND_PACKET_MAX;
            if (proto_rx_total_pack > (sizeof(proto_rx_buf) / PROTO_SEND_PACKET_MAX)) {
                log_error("proto rx buf overflow\n");
                proto_rx_continue = 0;
                return;
            }
            proto_rx_continue = proto_rx_total_pack - 1;
            memcpy(&proto_rx_buf[0], buf, PROTO_SEND_PACKET_MAX);
            return;
        }
        memcpy(proto_rx_buf, buf, frame_len);
        proto_rx_total_len = frame_len;
    }

check_frame:
    if (PROTO_TAIL_TAG != proto_rx_buf[proto_rx_total_len - 1]) {
        proto_rx_continue = 0;
        log_error("proto tail err\n");
        return;
    }
    log_info("proto frame ok, ch=0x%x, len=%d:", proto_rx_channel, proto_rx_total_len);
    log_info_hexdump(proto_rx_buf, proto_rx_total_len);

    proto_dispatch(proto_rx_buf);
    proto_rx_continue = 0;
}
#endif
