#ifndef __BLE_FMY_OTA_H__
#define __BLE_FMY_OTA_H__

#include "typedef.h"
#include "app_config.h"
#include "third_party/fmna/fmna_api.h"
#include "ble_fmy_cfg.h"

#ifdef CONFIG_CPU_BD47
#include "dual_bank_updata_api.h"
#else
#include "dual_bank_updata_api_v2.h"
#endif


#if (CONFIG_APP_FINDMY) || (CONFIG_APP_FMY_FHN_DUAL)


typedef enum {
    FMY_OTA_STATE_IDLE = 0,
    FMY_OTA_STATE_REQ,
    FMY_OTA_STATE_CHECK_FILESIZE,
    FMY_OTA_STATE_WRITE_DATA,
    FMY_OTA_STATE_COMPLETE,
    FMY_OTA_STATE_WRITE_ERROR,
} fmy_ota_st_e;

uint8_t dual_bank_update_verify_without_crc(void);
int fmy_ota_process(uarp_cmd_type_t cmd_type, uint8_t *recv_data, uint32_t recv_len);

#endif
#endif
