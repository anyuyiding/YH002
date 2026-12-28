#include "includes.h"
#include "uart.h"
#include "gpio.h"
#include "scale_uart.h"

#define LOG_TAG_CONST       SCALE_UART
#define LOG_TAG             "[scale_uart]"
#include "log.h"

#define SCALE_UART_RX_BUF_SIZE      64

/* 调试开关: 1-打印串口接收到的原始数据和解析结果, 0-关闭 */
#define SCALE_UART_RX_DEBUG         1

/* DMA接收缓存, 要求4字节对齐 */
static u8 scale_uart_dma_buf[SCALE_UART_RX_BUF_SIZE] ALIGNED(4);
/* 从DMA缓存读出的数据 */
static u8 scale_uart_rx_buf[SCALE_UART_RX_BUF_SIZE];
/* 发送缓存, 要求DMA可用且发送完成前有效 */
static u8 scale_uart_tx_buf[5] ALIGNED(4);

static scale_uart_rx_cb_t scale_uart_rx_cb = NULL;
static u8 scale_uart_inited = 0;

/* 接收组帧状态 */
static u8 scale_frame_len = 0;
static struct scale_uart_msg scale_rx_msg;

/*
 * 逐字节组帧: FF BB 04 type weight_h weight_l state 04 FE
 */
static void scale_uart_parse_byte(u8 data)
{
    if (scale_frame_len == 0) {
        if (data == 0xFF) {
            scale_rx_msg.raw[scale_frame_len++] = data;
        }
        return;
    }

    if (scale_frame_len == 1) {
        if (data == 0xBB) {
            scale_rx_msg.raw[scale_frame_len++] = data;
        } else if (data != 0xFF) {
            scale_frame_len = 0;
        }
        return;
    }

    scale_rx_msg.raw[scale_frame_len++] = data;
    if (scale_frame_len < SCALE_FRAME_LEN) {
        return;
    }
    scale_frame_len = 0;

    /* 帧校验: 长度字节与帧尾 */
    if ((scale_rx_msg.raw[2] != 0x04) ||
        (scale_rx_msg.raw[7] != 0x04) ||
        (scale_rx_msg.raw[8] != 0xFE)) {
        return;
    }

    scale_rx_msg.type   = scale_rx_msg.raw[3];
    scale_rx_msg.weight = ((u16)scale_rx_msg.raw[4] << 8) | scale_rx_msg.raw[5];
    scale_rx_msg.state  = scale_rx_msg.raw[6];

#if SCALE_UART_RX_DEBUG
    log_info("[frame]type:0x%02x weight:0x%04x state:0x%02x",
             scale_rx_msg.type, scale_rx_msg.weight, scale_rx_msg.state);
#endif

    if (scale_uart_rx_cb) {
        scale_uart_rx_cb(&scale_rx_msg);
    }
}

static void scale_uart_irq_cb(uart_dev uart_num, enum uart_event event)
{
    s32 r_len;
    s32 i;

    if (event & (UART_EVENT_RX_DATA | UART_EVENT_RX_TIMEOUT)) {
        r_len = uart_recv_bytes(uart_num, scale_uart_rx_buf, SCALE_UART_RX_BUF_SIZE);
#if SCALE_UART_RX_DEBUG
        if (r_len > 0) {
            log_info("[rx]len:%d", r_len);
            log_info_hexdump(scale_uart_rx_buf, r_len);
        }
#endif
        for (i = 0; i < r_len; i++) {
            scale_uart_parse_byte(scale_uart_rx_buf[i]);
        }
    }

    if (event & UART_EVENT_RX_FIFO_OVF) {
        log_error("uart[%d] rx fifo ovf", uart_num);
        scale_frame_len = 0;
    }
}

int scale_uart_init(void)
{
    int ret;

    if (scale_uart_inited) {
        return 0;
    }

    const struct uart_config config = {
        .baud_rate = SCALE_UART_BAUDRATE,
        .tx_pin = SCALE_UART_TX_PIN,
        .rx_pin = SCALE_UART_RX_PIN,
        .parity = UART_PARITY_DISABLE,  //1bit start + 8bit data + 1bit stop
        .tx_wait_mutex = 0,             //0:支持中断调用,不互斥
    };

    const struct uart_dma_config dma = {
        .rx_timeout_thresh = 3 * 10000000 / SCALE_UART_BAUDRATE, //约3个byte时间
        .event_mask = UART_EVENT_RX_DATA | UART_EVENT_RX_TIMEOUT | UART_EVENT_RX_FIFO_OVF,
        .irq_priority = 3,
        .irq_callback = scale_uart_irq_cb,
        .rx_cbuffer = scale_uart_dma_buf,
        .rx_cbuffer_size = SCALE_UART_RX_BUF_SIZE,
        .frame_size = SCALE_UART_RX_BUF_SIZE,
    };

    ret = uart_init(SCALE_UART_INDEX, &config);
    if (ret < 0) {
        log_info(">>>>>>>>>>>>>>>>>>>>>>uart init error %d", ret);
        return ret;
    }

    ret = uart_dma_init(SCALE_UART_INDEX, &dma);
    if (ret < 0) {
        log_info(">>>>>>>>>>>>>>>>>>>>>>uart dma init error %d", ret);
        uart_deinit(SCALE_UART_INDEX);
        return ret;
    }

    scale_frame_len = 0;
    scale_uart_inited = 1;
    log_info(">>>>>>>>>>>>>>>>>>>>>>scale uart init ok, baud:%d", SCALE_UART_BAUDRATE);

    return 0;
}

/* 串口对应的引脚复用功能号 */
static enum gpio_function scale_uart_tx_func(void)
{
    switch (SCALE_UART_INDEX) {
    case UART_NUM_0:
        return PORT_FUNC_UART0_TX;
    case UART_NUM_2:
        return PORT_FUNC_UART2_TX;
    default:
        return PORT_FUNC_UART1_TX;
    }
}

static enum gpio_function scale_uart_rx_func(void)
{
    switch (SCALE_UART_INDEX) {
    case UART_NUM_0:
        return PORT_FUNC_UART0_RX;
    case UART_NUM_2:
        return PORT_FUNC_UART2_RX;
    default:
        return PORT_FUNC_UART1_RX;
    }
}

void scale_uart_deinit(void)
{
    if (scale_uart_inited) {
        uart_deinit(SCALE_UART_INDEX);
        scale_uart_inited = 0;
    }
    scale_frame_len = 0;

    /*
     * 释放引脚复用并拉低: 串口空闲时TX为高电平, 会经从机IO的保护二极管
     * 反灌到从机电源网络, 所以关闭时必须把TX改成输出低
     */
    gpio_disable_function(IO_PORT_SPILT(SCALE_UART_TX_PIN), scale_uart_tx_func());
    gpio_disable_function(IO_PORT_SPILT(SCALE_UART_RX_PIN), scale_uart_rx_func());
    gpio_set_mode(IO_PORT_SPILT(SCALE_UART_TX_PIN), PORT_OUTPUT_LOW);
    gpio_set_mode(IO_PORT_SPILT(SCALE_UART_RX_PIN), PORT_INPUT_PULLDOWN_LEVEL1);
}

/* 重新初始化通信脚: 先关闭再按9600重新初始化 */
int scale_uart_restart(void)
{
    scale_uart_deinit();
    return scale_uart_init();
}

/*
 * 关闭串口并把通信脚拉低
 * TX输出低, RX下拉输入(不主动驱动, 避免与从机TX冲突)
 */
void scale_uart_close(void)
{
    scale_uart_deinit();
}

void scale_uart_register_rx_callback(scale_uart_rx_cb_t cb)
{
    scale_uart_rx_cb = cb;
}

/* 串口工作期间需要保持唤醒: 本芯片UART不支持接收唤醒, 进深睡会丢数据 */
u8 scale_uart_need_awake(void)
{
    return scale_uart_inited;
}

int scale_uart_send_cmd(u8 cmd)
{
    s32 ret;

    if (!scale_uart_inited) {
        return -1;
    }

    scale_uart_tx_buf[0] = 0xFF;
    scale_uart_tx_buf[1] = 0xAA;
    scale_uart_tx_buf[2] = cmd;
    scale_uart_tx_buf[3] = cmd;
    scale_uart_tx_buf[4] = 0xFE;

#if SCALE_UART_RX_DEBUG
    log_info("[tx]cmd:0x%02x", cmd);
    log_info_hexdump(scale_uart_tx_buf, sizeof(scale_uart_tx_buf));
#endif

    ret = uart_send_blocking(SCALE_UART_INDEX, scale_uart_tx_buf, sizeof(scale_uart_tx_buf), 50);
    if (ret != (s32)sizeof(scale_uart_tx_buf)) {
        log_error("scale uart send error %d", ret);
        return -1;
    }

    return 0;
}

int scale_uart_send_idle_cmd(void)
{
    return scale_uart_send_cmd(SCALE_CMD_IDLE);
}

int scale_uart_send_tare_cmd(void)
{
    return scale_uart_send_cmd(SCALE_CMD_TARE);
}

extern void led_dp_breath(void);
extern void led_dp_off(void);

//启动称重
int scale_uart_send_calib_cmd(void)
{
    log_info(">>>>>>>>>>>>>>>>>>>>启动称重, 发送05");
    gpio_set_mode(PORTA, PORT_PIN_5, PORT_OUTPUT_HIGH);

    scale_uart_restart();
    led_dp_breath();

    return scale_uart_send_cmd(SCALE_CMD_CALIB);
}

//退出
int scale_uart_send_calib_exit_cmd(void)
{
    /* 先发退出命令(串口还在), 再关串口、断电, 否则命令发不出去 */
    int ret = scale_uart_send_cmd(SCALE_CMD_CALIB_EXIT);

    scale_uart_close();
    gpio_set_mode(PORTA, PORT_PIN_5, PORT_INPUT_PULLDOWN_LEVEL1);
    led_dp_off();

    return ret;
}
