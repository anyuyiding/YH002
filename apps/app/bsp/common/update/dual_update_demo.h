#ifndef _DUAL_UPDATE_DEMO_H_
#define _DUAL_UPDATE_DEMO_H_

extern u8 db_update_packet[300];

void app_db_updata_event_to_user(u8 event, u32 value);
int dual_ota_app_data_deal(u32 msg, u8 *buf, u32 len);

#endif
