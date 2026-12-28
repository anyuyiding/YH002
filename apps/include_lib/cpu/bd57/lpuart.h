#ifndef _LPUART_H
#define _LPUART_H

#include "typedef.h"
#include "circular_buf.h"



enum lpuart_parity : u8 {
    LPUART_PARITY_all_0 = 0,
    LPUART_PARITY_all_1,
    LPUART_PARITY_EVEN,
    LPUART_PARITY_ODD,
    LPUART_PARITY_DISABLE,
};
enum lpuart_mute_mode : u8 {
    LPUART_MUTE_DIS = 0,
    LPUART_MUTE_ADDR,//匹配地址后接收数据到fifo(条件:addr bit7=1,data bit7=0)
    LPUART_MUTE_IDLE,//匹配idle后接收数据到fifo(条件:无)
    LPUART_MUTE_IDLE_ADDR,//idle+地址匹配后接收数据到fifo(条件:无)
};
enum lpuart_wken_type : u16 {
    LPUART_WKEN_DIS = 0,
    LPUART_WKEN_IDLE = BIT(6),
    LPUART_WKEN_START_BIT = BIT(4),
    LPUART_WKEN_ADDR = BIT(3),
    LPUART_WKEN_FIFO_OF = BIT(5),
    LPUART_WKEN_FIFO_FULL = BIT(0),
    LPUART_WKEN_FIFO_HALF_FULL = BIT(2),
    // LPUART_WKEN_FIFO_EMPTY = BIT(1),
    LPUART_WKEN_RX_PND = BIT(8),
    LPUART_WKEN_CHK_PND = BIT(9),
};

enum lpuart_event : u8 {
    LPUART_EVENT_RX_DATA = 1,
    LPUART_EVENT_RX_FIFO_OVF = 2,     //接收缓冲区溢出
    LPUART_EVENT_RX_TIMEOUT = 4,      //数据帧接收完成
    LPUART_EVENT_PARITY_ERR = 8,      //奇偶校验错误
    LPUART_EVENT_RX_CBUF_OVF = 16,    //cbuf溢出
};

struct lpuart_config {
    cbuffer_t cbuf;
    u32 rx_cbuffer_size;
    void *rx_cbuffer;

    u32 baud_rate;//不高于115200

    void (*irq_callback)(enum lpuart_event);      //推送到调用者的线程执行
    enum lpuart_event event_mask;

    u16 rx_pin; //不使用时配0xffff
    u16 wken_type;//enum lpuart_wken_type
    u16 addr;//匹配地址
    enum lpuart_mute_mode mute_mode;//匹配模式
    enum lpuart_parity parity;
    u8 irq_priority;//中断优先级:<7
    u8 idle_bit_num; //空闲帧bit数
    u8 rx_inv; //接收电平取反
    u8 rx_bypass; //0:滤波输入, 1:直接输入
    u8 big_endian; //0:LSB->MSB, 1:MSB->LSB
};
int lpuart_init(const struct lpuart_config *cfg);
void lpuart_fifo_reset();
s32 lpuart_get_recv_len();
s32 lpuart_recv_bytes(void *buf, u32 len);

void lpuart_lowpower_firtst_recv();//half,加idle中断
void lpuart_copy_fifo_poff_kst();
s32 lpuart_add_lowpower_reserve_time();
void lpuart_dump();
#endif

