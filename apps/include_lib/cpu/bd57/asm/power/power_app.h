#ifndef __POWER_APP_H__
#define __POWER_APP_H__

void power_early_flowing();
int power_later_flowing();

void board_power_init();
int p33_sfr_save_byte(u8 d1, u8 d2, u8 d3, u8 d4);
int p33_sfr_read_byte(u8 *d1, u8 *d2, u8 *d3, u8 *d4);
void system_reset_flag(enum RESET_FLAG flag);
#endif
