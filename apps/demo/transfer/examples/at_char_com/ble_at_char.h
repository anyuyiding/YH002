#ifndef _BLE_AT_CHAR_H
#define _BLE_AT_CHAR_H

#include <stdint.h>
#include "app_config.h"


//ATT缓存的buffer支持缓存数据包个数
#define ATT_PACKET_NUMS_MAX       (2)

//ATT缓存的buffer大小,  note: need >= 23,可修改
#define ATT_SEND_CBUF_SIZE        (ATT_PACKET_NUMS_MAX * (ATT_PACKET_HEAD_SIZE + ATT_LOCAL_MTU_SIZE))

void atchar_bt_ble_before_start_init(void);
void atchar_bt_ble_init(void);
void atchar_bt_ble_exit(void);
void atchar_ble_module_enable(uint8_t en);
#endif
