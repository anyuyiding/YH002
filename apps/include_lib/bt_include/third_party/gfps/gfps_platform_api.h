#ifndef _GFPS_PLATFORM_API_H_
#define _GFPS_PLATFORM_API_H_

//#include "system/includes.h"


extern void *gfps_app_ble_hdl;
extern int gfps_all_init(void);
extern int gfps_all_exit(void);
extern void gfps_ble_profile_init(void);
extern int gfps_bt_ble_adv_enable(u8 enable);
extern void gfps_tx_power_set(u8 value);
extern void gfps_set_model_id(uint8_t *model_id);
extern void gfps_set_anti_spoofing_public_key(char *public_key);
extern void gfps_set_anti_spoofing_private_key(char *private_key);
extern void gfps_is_tws_master_callback_register(bool (*handler)(void));
extern int gfps_message_deal_handler(int id, int opcode, u8 *data, u32 len);
extern void gfps_message_callback_register(int (*handler)(int id, int opcode, u8 *data, u32 len));

// post 到APP线程处理，APP线程调用 gfps_task_event_deal
typedef int (*gfps_task_post_callback_t)(u32 event, void *buffer, uint16_t buffer_size);
#define GFPS_EVENT_ATT_WRITE            0x01
extern void gfps_task_event_deal(u32 event, void *buffer, uint16_t buffer_size);
extern void gfps_register_task_event_post(gfps_task_post_callback_t callback);

// GFPS 的一些事件回调
#define GFPS_EVENT_PAIRING_TIMEOUT            0x010
#define GFPS_EVENT_FHN_GET_SYS_TIME           0x100
typedef int (*gfps_event_callback_t)(u32 event, void *buffer, uint16_t buffer_size);
extern void gfps_register_event_callback(gfps_event_callback_t callback);


#define GFPS_ANC_TRANSPARENT_MODE   0x80
#define GFPS_OFF_MODE               0x20
#define GFPS_ANC_MODE               0x08
#define GFPS_ANC_ALL_MODE           (GFPS_ANC_TRANSPARENT_MODE | GFPS_OFF_MODE | GFPS_ANC_MODE)
extern void gfps_hearable_controls_enable(u8 enable);
extern void gfps_hearable_controls_update(u8 display_flag, u8 settable_flag, u8 current_state);

extern int gfps_tws_data_deal(u8 *data, int len);
extern bool get_gfps_pair_state(void);
extern void set_gfps_pair_state(u8 state);
extern void gfps_set_battery_ui_enable(uint8_t enable);
extern void gfps_set_pair_mode(void *priv);
extern void gfps_all_info_recover(u8 name_reset);
extern void gfps_sibling_sync_info();
extern int gfps_disconnect(void *addr);
extern void gfps_adv_interval_set(u16 value);
extern void gfps_non_discoverable_adv_interval_set(u16 value);
extern void gfps_fhn_adv_interval_set(u16 value);
extern void gfps_sibling_data_send(u8 type, u8 *data, u16 len);
extern int gfps_ble_adv_enable(u8 enable);
extern void gfps_battery_update(void);
extern u8 gfps_rfcomm_connect_state_get(void);
extern void gfps_rfcomm_connect_state_set(u8 state);
extern void gfps_edr_conn_handler(u8 *edr_addr, u8 flag);
extern int gfps_adv_state_get();

extern void gfps_sync_info_to_new_master(void);

#define GFPS_RING_STOP_ALL                              0X00
#define GFPS_RING_RIGHT                                 0X01
#define GFPS_RING_LEFT                                  0X02
#define GFPS_RING_ALL                                   0X03
extern int gfps_notify_ring_status(u8 status);


/************************************
       find hub network  api
************************************/

// fhn ring action 响铃的组件的位掩码
#define GFPS_FHN_RING_STOP_ALL                              0X00
#define GFPS_FHN_RING_RIGHT                                 0X01
#define GFPS_FHN_RING_LEFT                                  0X02
#define GFPS_FHN_RING_CASE                                  0X03
#define GFPS_FHN_RING_ALL                                   0XFF

// fhn ring volume
// 0x00：默认
// 0x01：低
// 0x02：中
// 0x03：高
#define FHN_RING_VOL_DEFAULT        (0)
#define FHN_RING_VOL_LOW            (1)
#define FHN_RING_VOL_MEDIUM         (2)
#define FHN_RING_VOL_HIGH           (3)

// ring stop reason
#define GFPS_FHN_RING_STOP_BY_KEY                           0x03    // 已停止(按下按钮)
extern int fhn_ring_stop(u8 stop_reason);

extern const u8 gfps_fhn_enable;

extern void dult_set_manufacturer_name(u8 *data, u8 len);
extern void dult_set_model_name(u8 *data, u8 len);
// Byte 0 : revision version number
// Byte 1 : minor version number
// Byte 2-3 : major version number
extern void dult_set_firmware_version(u8 *data, u8 len);

// 0x00 : Powered
// 0x01 : Non-rechargeable battery
// 0x02 : Rechargeable battery
// 0x03-0xFF : Reserved
extern void dult_set_battery_type(u8 type);

// 0x00 : Full
// 0x01 : Medium
// 0x02 : Low
// 0x03 : Critically low
extern void dult_set_battery_level(u8 level);

// 0b00：不支持电池电量指示(default)
// 0b01：电池电量正常
// 0b10：电池电量低
// 0b11：电池电量严重不足(需要尽快更换电池)
extern void fhn_set_bat_status(u8 status);

// 能够响铃的组件数量：
// 0x00：表示设备无法响铃。
// 0x01：表示只有一个组件能够响铃。(default)
// 0x02：表示两个组件（左耳塞和右耳塞）能够独立响铃。
// 0x03：表示左耳塞、右耳塞和耳机盒这三个组件能够独立响铃。
extern void fhn_set_ring_component_num(u8 num);

// 支持的选项包括：
// 0x00：无法选择铃声音量。(default)
// 0x01：可选择响铃音量。
extern void fhn_set_ring_volume_optional(u8 optional);

#endif


