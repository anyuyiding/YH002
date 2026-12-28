#pragma bss_seg(".uart_debug.data.bss")
#pragma data_seg(".uart_debug.data")
#pragma const_seg(".uart_debug.text.const")
#pragma code_seg(".uart_debug.text")
#pragma str_literal_override(".uart_debug.text.const")

#include "config.h"
#include "clock.h"
#include "uart_debug.h"
#include "uart.h"
#include "app_config.h"
#include "gpio.h"
/* #include "board_cfg.h" */

#if UART_DEBUG
//new uart driver

void debug_uart_init(u32 freq)
{
#ifdef CONFIG_DEBUG_ENABLE
    const struct uart_config debug_uart_config = {
        .baud_rate = freq,//TCFG_UART0_BAUDRATE
        .tx_pin = TCFG_UART0_TX_PORT,
#ifdef TCFG_UART0_RX_PORT
        .rx_pin = TCFG_UART0_RX_PORT,
#else
        .rx_pin = -1,
#endif
        .tx_wait_mutex = 0,//1:不支持中断调用,互斥,0:支持中断,不互斥
    };
    void uart_clk_src_cfg();
    uart_clk_src_cfg();
    uart_init(DEBUG_UART_NUM, &debug_uart_config);
#endif
}

static void ut_putchar(char a)
{
#if 0
    u32 ot = 10000;
    if (DEBUG_UART->TX_CON0 & BIT(0)) {

        DEBUG_UART->BUF = a;
        __asm__ volatile("csync");

        while ((DEBUG_UART->TX_CON0 & BIT(15)) == 0) {   //TX IDLE
            if (ot-- == 0) {
                break;
            }
        }
        DEBUG_UART->TX_CON0 |= BIT(13);  //清Tx pending
    }
#else
    /* if(a == '\n'){                          */
    /*     uart_log_putbyte(DEBUG_UART_NUM, '\r'); */
    /* }                                       */
    uart_log_putbyte(DEBUG_UART_NUM, a);
#endif
}

static int ut_getchar(void)
{
    return uart_getbyte(DEBUG_UART_NUM);
}
#endif

#if 0
char simple_ut_getchar(void)
{
    if (FALSE == libs_debug) {
        return 0;
    }
    char c;
    c = 0;
    if (DEBUG_UART->RX_CON0 & BIT(14)) {
        c = DEBUG_UART->BUF;
        DEBUG_UART->RX_CON0 |= BIT(12);

    }
    return c;
}

AT(..log_ut.text.cache.L2)
int putchar_in_ram(char a)
{
    if (FALSE == libs_debug) {
        return -1;
    }

    u32 i = 0x10000;
    if (!(DEBUG_UART->TX_CON0 & BIT(0))) {
        return -1;
    }
    while (((DEBUG_UART->TX_CON0 & BIT(15)) == 0) && (0 != i)) {  //TX IDLE
        i--;
    }
    DEBUG_UART->TX_CON0 |= BIT(13);  //清Tx pending

    DEBUG_UART->BUF = a;
    __asm__ volatile("csync");
    return a;
}
#endif

AT(.log_ut.text.cache.L2)
void putchar(char a)
{
#ifdef CONFIG_DEBUG_ENABLE
    ut_putchar(a);
#endif
}

char getchar(void)
{
    return ut_getchar();
    /* return simple_ut_getchar(); */
}


