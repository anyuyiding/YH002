#ifndef _USER_CFG_ID_H_
#define _USER_CFG_ID_H_

//=================================================================================//
//定义与APP CASE相关配置项范围[33 ~ 99], 其他范围id已有定义使用,详见sys_memory.h     //
//NOTE: 不同的example可以复用同一个ID,没用过该功能的ID也可以重新分配占用           //
//=================================================================================//
enum {
    CFG_BLE_BONDING_REMOTE_INFO  = 1,
    CFG_BLE_BONDING_REMOTE_INFO2 = 2,
    CFG_AAP_MODE_INFO            = 3,
    CFG_COORDINATE_ADDR          = 4,
    AT_CHAR_DEV_NAME             = 5,
    CFG_FMY_INFO                 = 6,
    CFG_FMNA_SOFTWARE_AUTH_START = 7,
    CFG_FMNA_SOFTWARE_AUTH_END   = (CFG_FMNA_SOFTWARE_AUTH_START + 4),
    CFG_GFPS_ACCOUNT_KEY         = 12,
    CFG_GFPS_PERSONAL_NAME       = 13,
    CFG_GFPS_FHN_DATA            = 14,
    CFG_LAST_SW_APP_ID           = 15,
};

#endif /* #ifndef _USER_CFG_ID_H_ */
