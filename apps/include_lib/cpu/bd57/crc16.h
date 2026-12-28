#ifndef __CPU_CRC16_H__
#define __CPU_CRC16_H__


#include "typedef.h"

extern u16 crc16_xmodem(const void *buff, u32 len, u16 crc);


u16 chip_crc16(void *ptr, u32 len);
// #define CRC16  chip_crc16
u16 CRC16(void *ptr, u32 len);
/* i_val: CRC校验初值 */
u16 CRC16_with_initval(const void *ptr, u32 len, u16 i_val);

#endif

