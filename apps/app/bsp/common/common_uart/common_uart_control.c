#include "includes.h"
#include "uart.h"
#include "gpio.h"
#include "app_config.h"
#include "common_uart_control.h"
#include "../update/dual_update_demo.h"
#ifdef CONFIG_CPU_BD57
#include "lpuart.h"
#endif

#define LOG_TAG         "[common_uart]"
#include "log.h"

#if TCFG_COMMON_UART_ENABLE
NOT_KEEP_RAM
static uint8_t uart_rx_ptr[COMMON_UART_RX_BUF_SIZE] ALIGNED(4);

NOT_KEEP_RAM
u8 uart_rx_data[COMMON_UART_RX_BUF_SIZE];

static void (*common_uart_irq_rx_handler_callback)(uint8_t *packet, uint32_t size) = NULL;
static int common_uart_num = COMMON_UART_INDEX;

/*
 * 低功耗相关：
 * 串口接收到数据后禁止系统进休眠，但第一包数据会丢，需要在发送正式数据前发送一个空包
 * 并在 UART_POWERLOW_TIMEOUT 时间内发出后续的有效包
 */
#define COMMON_UART_RX_POWERLOW_ENABLE     0 //低功耗状态下配置串口唤醒
#define LPUART_RX_ENABLE                   0 //低功耗串口使能

#if COMMON_UART_RX_POWERLOW_ENABLE
#include "asm/power/power_wakeup.h"
#define UART_POWERLOW_TIMEOUT 500 //unit: ms
static u16 uart_pl_timer = 0;   //用于计时进入休眠
static void uart_rx_wakeup_timeout_callback(void *priv)
{
    sleep_run_check_enalbe(1, SLEEP_EN_TYPE_UART);
    uart_pl_timer = 0;
}

static void uart_rx_wakeup_callback(P33_IO_WKUP_EDGE edge)
{
    sleep_run_check_enalbe(0, SLEEP_EN_TYPE_UART);
    if (uart_pl_timer == 0) {
        uart_pl_timer = sys_timeout_add(NULL, uart_rx_wakeup_timeout_callback, UART_POWERLOW_TIMEOUT);
    } else {
        sys_timer_modify(uart_pl_timer, UART_POWERLOW_TIMEOUT);
    }
}

static struct _p33_io_wakeup_config uart_rx_wakeup_config = {
    .pullup_down_mode = PORT_INPUT_PULLUP_10K,
    .gpio = COMMON_UART_RX_PIN,
    .edge = FALLING_EDGE,
    .filter = PORT_FLT_DISABLE,
    .callback = uart_rx_wakeup_callback,
};
#endif

/*************************************************************************************************/
/*!
 *  \brief    注册转串口函数
 *
 *  \param    rx_cb:函数指针
 *
 *  \return
 *
 *  \note       内部调用
 */
/*************************************************************************************************/

void common_uart_regiest_receive_callback(void *rx_cb)
{
    common_uart_irq_rx_handler_callback = rx_cb;
}

/*************************************************************************************************/
/*!
 *  \brief      发送数据到串口
 *
 *  \param      [in] buffer:数据buf   size：大小
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/

s32 common_uart_send_data(const void *buffer, uint32_t size)
{
    return uart_send_bytes(common_uart_num, buffer, size);
}

/*************************************************************************************************/
/*!
 *  \brief      uart操作回调函数
 *
 *  \param      [in] uart_num:串口号 uart_event:事件
 *
 *  \return
 *
 *  \note       内部调用
 */
/*************************************************************************************************/
static void common_uart_irq_func(int uart_num, enum uart_event event)
{
    u16 r_len;

    if (event & UART_EVENT_TX_DONE) {
        log_info("uart[%d] tx done", uart_num);
        return;
    }

    if (event & UART_EVENT_RX_DATA) {
        // 串口RX功能需要关低功耗
        r_len = uart_recv_bytes(uart_num, uart_rx_data, COMMON_UART_RX_BUF_SIZE);
        log_info_hexdump(uart_rx_data, r_len);
        log_info("uart[%d] rx frame full , rx len: %d", uart_num, r_len);
    }
    if (event & UART_EVENT_RX_TIMEOUT) {
        // 串口RX功能需要关低功耗
        r_len = uart_recv_bytes(uart_num, uart_rx_data, COMMON_UART_RX_BUF_SIZE);
        log_info_hexdump(uart_rx_data, r_len);
        log_info("uart[%d] rx timerout data, rx len: %d", uart_num, r_len);
#if (!(CONFIG_DOUBLE_BANK_ENABLE && CONFIG_DB_UPDATE_DATA_GENERATE_EN && CONFIG_ONLY_GRENERATE_ALIGN_4K_CODE))
        if (common_uart_irq_rx_handler_callback) {
            common_uart_irq_rx_handler_callback(uart_rx_data, COMMON_UART_RX_BUF_SIZE);
        }
#endif
    }

#if (CONFIG_DOUBLE_BANK_ENABLE && CONFIG_DB_UPDATE_DATA_GENERATE_EN && CONFIG_ONLY_GRENERATE_ALIGN_4K_CODE)
    if (event & UART_EVENT_RX_TIMEOUT || event & UART_EVENT_RX_DATA) {
        memset(db_update_packet, 0, sizeof(db_update_packet));
        memcpy(db_update_packet, uart_rx_data, r_len);
        if (r_len) {
            app_db_updata_event_to_user(0, (u32)r_len);
        }
    }
#endif

    if (event & UART_EVENT_RX_FIFO_OVF) {
        log_info("uart[%d] rx fifo ovf", uart_num);
    }
}

/*************************************************************************************************/
/*!
 *  \brief      lpuart操作回调函数
 *
 *  \param      [in] lpuart_event:事件
 *
 *  \return
 *
 *  \note       内部调用
 */
/*************************************************************************************************/
#if LPUART_RX_ENABLE
static void lpuart_irq_func(enum lpuart_event event)
{
    u16 rx_len;

    if (event & UART_EVENT_RX_DATA) {
        s32 rx_len = lpuart_get_recv_len();
        lpuart_recv_bytes(uart_rx_data, rx_len);
        log_info("lpuart data");
    }

    if (event & LPUART_EVENT_RX_TIMEOUT) {
        log_info("lpuart[] rx timerout data");
        s32 rx_len = lpuart_get_recv_len();
        lpuart_recv_bytes(uart_rx_data, rx_len);
        log_info("rx_len:%d", rx_len);
        printf_buf(uart_rx_data, rx_len);

#if (!(CONFIG_DOUBLE_BANK_ENABLE && CONFIG_DB_UPDATE_DATA_GENERATE_EN && CONFIG_ONLY_GRENERATE_ALIGN_4K_CODE))
        if (common_uart_irq_rx_handler_callback) {
            common_uart_irq_rx_handler_callback(uart_rx_data, rx_len);
        }
#endif
    }

#if (CONFIG_DOUBLE_BANK_ENABLE && CONFIG_DB_UPDATE_DATA_GENERATE_EN && CONFIG_ONLY_GRENERATE_ALIGN_4K_CODE)
    if (event & UART_EVENT_RX_TIMEOUT || event & UART_EVENT_RX_DATA) {
        memset(db_update_packet, 0, sizeof(db_update_packet));
        memcpy(db_update_packet, uart_rx_data, rx_len);
        if (rx_len) {
            app_db_updata_event_to_user(0, (u32)rx_len);
        }
    }
#endif



    if (event & LPUART_EVENT_RX_FIFO_OVF) {
        log_info("lpuart[] rx fifo ovf");
    }

    if (event & LPUART_EVENT_RX_CBUF_OVF) {
        log_info("lpuart[] cbuf ovf");
    }
}
#endif

/*************************************************************************************************/
/*!
 *  \brief      获取当前uart的串口号
 *
 *  \param      [in]
 *
 *  \return     true or false
 *
 *  \note
 */
/*************************************************************************************************/
int common_uart_get_num(void)
{
    return common_uart_num;
}

/*************************************************************************************************/
/*!
 *  \brief      uart初始化
 *
 *  \param      [in]
 *
 *  \return     true or false
 *
 *  \note
 */
/*************************************************************************************************/
void common_uart_init(uint32_t _baud_rate, uint16_t _tx_pin, uint16_t _rx_pin)
{
    const struct uart_config config = {
        .baud_rate = _baud_rate,
        .tx_pin = _tx_pin,
#if LPUART_RX_ENABLE
        .rx_pin = 0xffff,
#else
        .rx_pin = _rx_pin,
#endif
        .parity = UART_PARITY_DISABLE,
        .tx_wait_mutex = 0,//1:不支持中断调用,互斥,0:支持中断,不互斥
    };
    log_info(">>>>>>>>>>>>>>>>>>>>");
    log_info("uart_rx_ptr:0x%x", uart_rx_ptr);
    /* log_info("frame_ptr:%d", frame_ptr); */

    int ut = uart_init(COMMON_UART_INDEX, &config);
    common_uart_num = ut;
    if (ut < 0) {
        log_error("init error %d", ut);
    } else {
        log_info("init ok %d", ut);
    }

#if LPUART_RX_ENABLE
    struct lpuart_config lpuart_cfg = {
        .rx_pin = _rx_pin, //不使用时配0xffff,当rx_pin == tx_pin 的时候为单线半双工通讯模式
        .baud_rate = _baud_rate,//不高于115200
        .idle_bit_num = 9, //空闲帧bit数
        .parity = LPUART_PARITY_DISABLE,
        .rx_inv = 0, //接收电平取反
        .rx_bypass = 0, //0:滤波输入, 1:直接输入
        .big_endian = 0, //0:LSB->MSB, 1:MSB->LSB
        .wken_type = LPUART_WKEN_START_BIT,//enum lpuart_wken_type
        .irq_priority = 7,//7
        .mute_mode = LPUART_MUTE_IDLE,
        .addr = 0x5b,//匹配地址

        .rx_cbuffer_size = COMMON_UART_RX_BUF_SIZE,
        .rx_cbuffer = uart_rx_ptr,
        .irq_callback = lpuart_irq_func,      //推送到调用者的线程执行
        .event_mask = LPUART_EVENT_RX_TIMEOUT | LPUART_EVENT_RX_FIFO_OVF | LPUART_EVENT_RX_CBUF_OVF,
    };

    int er = lpuart_init(&lpuart_cfg);
    if (er < 0) {
        log_error("lpuart init error %d", er);
    } else {
        log_info("lpuart init ok %d", er);
    }
#else
    const struct uart_dma_config dma = {
        .rx_timeout_thresh = 100,
        .frame_size = COMMON_UART_RX_BUF_SIZE,
        .event_mask = UART_EVENT_TX_DONE | UART_EVENT_RX_DATA | UART_EVENT_RX_FIFO_OVF | UART_EVENT_RX_TIMEOUT,
        .irq_priority = 3,
        .irq_callback = common_uart_irq_func,
        .rx_cbuffer = uart_rx_ptr,
        .rx_cbuffer_size = COMMON_UART_RX_BUF_SIZE,
    };

    int r = uart_dma_init(COMMON_UART_INDEX, &dma);
    if (r < 0) {
        log_error("dma init error %d", ut);
    } else {
        log_info("dma init ok %d", ut);
    }
#endif

#if COMMON_UART_RX_POWERLOW_ENABLE
    p33_io_wakeup_port_init(&uart_rx_wakeup_config);
    p33_io_wakeup_enable(uart_rx_wakeup_config.gpio, 1);
#endif

    // 打印当前所有串口资源
    uart_dump();
}
#endif

