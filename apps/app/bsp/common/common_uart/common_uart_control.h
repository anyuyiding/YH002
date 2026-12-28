#ifndef __BLE_UART_CONTROL__
#define __BLE_UART_CONTROL__

#if (CONFIG_DOUBLE_BANK_ENABLE && CONFIG_DB_UPDATE_DATA_GENERATE_EN && CONFIG_ONLY_GRENERATE_ALIGN_4K_CODE)
#define  COMMON_UART_RX_BUF_SIZE              300
#else
#define  COMMON_UART_RX_BUF_SIZE              64
#endif

void common_uart_init(uint32_t _baud_rate, uint16_t _tx_pin, uint16_t _rx_pin);
void common_uart_regiest_receive_callback(void *rx_cb);
s32 common_uart_send_data(const void *buffer, uint32_t size);
#endif
