#ifndef __SCALE_UART_H__
#define __SCALE_UART_H__

#include "typedef.h"
#include "uart_types.h"
#include "gpio.h"

/*
 * 电子秤 ADC 芯片串口通信协议(主机:蓝牙芯片, 从机:芯海ADC芯片)
 * 9600bps, 1bit start + 8bit data + 1bit stop, 无校验
 *
 * 主机 -> 从机: FF AA cmd cmd FE
 * 从机 -> 主机: FF BB 04 type weight_h weight_l state 04 FE
 */

/* 硬件配置, 可按实际原理图在板级配置中重定义 */
#ifndef SCALE_UART_INDEX
#define SCALE_UART_INDEX        UART_NUM_1
#endif

#ifndef SCALE_UART_BAUDRATE
#define SCALE_UART_BAUDRATE     9600
#endif

#ifndef SCALE_UART_TX_PIN
#define SCALE_UART_TX_PIN       IO_PORTA_09
#endif

#ifndef SCALE_UART_RX_PIN
#define SCALE_UART_RX_PIN       IO_PORTA_10
#endif

/* 主机下发命令 */
#define SCALE_CMD_IDLE          0x02    //从机进入空闲模式
#define SCALE_CMD_TARE          0x04    //去皮
#define SCALE_CMD_CALIB         0x05    //从机进入标定模式
#define SCALE_CMD_CALIB_EXIT    0x06    //从机退出标定模式

/* 从机上传信息类型(帧中 type 字段) */
#define SCALE_INFO_WEIGHT       0x00    //上传重量信息
#define SCALE_INFO_CALIB        0x01    //上传标定信息

/* 重量状态(type = SCALE_INFO_WEIGHT 时的 state 字段) */
#define SCALE_WEIGHT_POSITIVE   0x00    //正重量
#define SCALE_WEIGHT_NEGATIVE   0x01    //负重量
#define SCALE_WEIGHT_OVERLOAD   0x02    //超载

/* 标定状态(type = SCALE_INFO_CALIB 时的 state 字段) */
#define SCALE_CALIB_ZERO        0x00    //标定抓零
#define SCALE_CALIB_POINT1      0x01    //标定第1个重量
#define SCALE_CALIB_POINT2      0x02    //标定第2个重量
#define SCALE_CALIB_FINISH      0x05    //标定结束
#define SCALE_CALIB_ERROR       0xFF    //标定出错并退出标定

#define SCALE_FRAME_LEN         9       //从机上传帧长度

struct scale_uart_msg {
    u8  type;           //SCALE_INFO_WEIGHT / SCALE_INFO_CALIB
    u8  state;          //重量状态或标定状态
    u16 weight;         //重量值, 高字节在前
    u8  raw[SCALE_FRAME_LEN];   //完整原始帧
};

typedef void (*scale_uart_rx_cb_t)(const struct scale_uart_msg *msg);

/*
 * 初始化串口(9600)及接收解析, 成功后即可接收从机上传的数据
 * return 0:成功, <0:失败
 */
int scale_uart_init(void);

/* 关闭串口 */
void scale_uart_deinit(void);

/*
 * 重新初始化通信脚: 先关闭串口, 再重新初始化为9600串口
 * return 0:成功, <0:失败
 */
int scale_uart_restart(void);

/*
 * 关闭串口并把通信脚拉低
 * TX输出低(避免空闲高电平经从机IO反灌供电), RX下拉输入(避免悬空噪声)
 */
void scale_uart_close(void);

/*
 * 注册接收回调, 解析到一包完整上传帧后回调
 * 注意: 回调在串口驱动处理线程中执行, 不要在回调里做耗时操作
 */
void scale_uart_register_rx_callback(scale_uart_rx_cb_t cb);

/* 发送命令通用接口, 组帧: FF AA cmd cmd FE */
int scale_uart_send_cmd(u8 cmd);

/*
 * 串口工作期间是否需要禁止深度休眠
 * 本芯片UART不支持接收唤醒, 进深睡会丢数据, 返回1表示需要保持唤醒
 */
u8 scale_uart_need_awake(void);

/* 从机进入空闲模式: FF AA 02 02 FE */
int scale_uart_send_idle_cmd(void);

/* 去皮: FF AA 04 04 FE */
int scale_uart_send_tare_cmd(void);

/* 从机进入标定模式: FF AA 05 05 FE */
int scale_uart_send_calib_cmd(void);

/* 从机退出标定模式: FF AA 06 06 FE */
int scale_uart_send_calib_exit_cmd(void);

#endif
