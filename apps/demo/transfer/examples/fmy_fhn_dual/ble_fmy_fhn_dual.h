// binary representation
// attribute size in bytes (16), flags(16), handle (16), uuid (16/128), value(...)

#ifndef _BLE_FMY_H
#define _BLE_FMY_H

#if CONFIG_APP_FMY_FHN_DUAL

//------------------------------------------------------------------
//------------------------------------------------------------------

void fmy_fhn_dual_bt_ble_before_start_init(void);
void fmy_fhn_dual_bt_ble_init(void);
void fmy_fhn_dual_bt_ble_exit(void);
void fmy_fhn_dual_ble_module_enable(uint8_t en);
void fmy_fhn_dual_key_deal_test(uint8_t key_type, uint8_t key_value);

//--------------------------------------------------------------------------------

#endif
#endif

