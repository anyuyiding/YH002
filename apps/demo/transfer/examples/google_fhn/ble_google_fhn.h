// binary representation
// attribute size in bytes (16), flags(16), handle (16), uuid (16/128), value(...)

#ifndef _BLE_GOOGLE_FHN_H
#define _BLE_GOOGLE_FHN_H

#include <stdint.h>
#include "app_config.h"
#include "gatt_common/le_gatt_common.h"

#if (CONFIG_APP_GOOGLE_FHN) || (CONFIG_APP_FMY_FHN_DUAL)

#define  SOUND_TICKS_MS                  (500)

#define  PORT_DIR_OUPUT                         0
#define  PORT_DIR_INPUT                         1
#define  PORT_VALUE_HIGH                        1
#define  PORT_VALUE_LOW                         0

#ifdef SOUND_GPIO_PORT
#if (SOUND_PASSIVE_BUZZER == GPIO_MODE)
#define FHN_DEV_SOUND_STATE(ON_OFF)                gpio_write(SOUND_GPIO_PORT, ON_OFF);
#define FHN_DEV_SOUND_INIT()                       port_io_init(SOUND_GPIO_PORT, PORT_DIR_OUPUT);
#define FHN_DEV_SOUND_DEINIT()                     gpio_deinit(IO_PORT_SPILT(SOUND_GPIO_PORT));
#else
#define FHN_DEV_SOUND_STATE(ON_OFF)                fhn_sound_passive_onoff(ON_OFF);
#define FHN_DEV_SOUND_INIT()                       fhn_sound_passive_buzzer_init();
#define FHN_DEV_SOUND_DEINIT()                     fhn_sound_passive_buzzer_deinit();
#endif

#else
#define FHN_DEV_SOUND_STATE(ON_OFF)                //no used;
#define FHN_DEV_SOUND_INIT()                       //no used;
#define FHN_DEV_SOUND_DEINIT()                     //no used
#endif

extern void google_fhn_key_deal_test(uint8_t key_type, uint8_t key_value);
extern void fhn_state_idle_set_active(uint8_t active);
void google_fhn_ble_profile_init(void);
void google_fhn_bt_ble_init(void);
void google_fhn_bt_ble_exit(void);
void google_fhn_ble_module_enable(uint8_t en);
void fhn_device_init();
void fhn_device_deinit();
int fhn_set_clock_high_en(uint8_t enable);

#endif

#endif
