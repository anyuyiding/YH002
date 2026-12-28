// binary representation
// attribute size in bytes (16), flags(16), handle (16), uuid (16/128), value(...)

#ifndef _BLE_FMY_CFG_H
#define _BLE_FMY_CFG_H

#include <stdint.h>
#include "app_config.h"
#include "gatt_common/le_gatt_common.h"
#include "fmna_api.h"


#if (CONFIG_APP_FINDMY)  || (CONFIG_APP_FMY_FHN_DUAL)

//===============================================================
//log 调试模式配置
#ifdef CONFIG_DEBUG_ENABLE
#define FMY_DEBUG_PRINT_EN         1//debug log enable
#else
#define FMY_DEBUG_PRINT_EN         0//debug log enable
#endif

#define FMY_CPU_TRACE_POS()        printf("%s,%d",__FUNCTION__,__LINE__)

//===============================================================
//配置debug模式还是production
#define  TOKEN_ID_PRODUCTION_MODE                     0 //0--debug, 1--production

//配置写入的token是base64格式还是HEX格式
#define  UUID_TOKEN_IS_BASE64_MODE                    0 //0--hex,   1--base64

#if(TOKEN_ID_PRODUCTION_MODE)
#define  FMY_DEBUG_SERVICE_ENABLE                     0
#else
#define  FMY_DEBUG_SERVICE_ENABLE                     1
#endif

//===============================================================
//用户信息修改
//firmware version config
#define  FMY_FW_VERSION_MAJOR_NUMBER                  1
#define  FMY_FW_VERSION_MINOR_NUMBER                  0
#define  FMY_FW_VERSION_REVISION_NUMBER               6

//厂商信息
#define FMY_CUSTOM_INFO_TEST_EN         0//for test product

#if !FMY_CUSTOM_INFO_TEST_EN
#define USER_FMY_MANUFACTURER_NAME      "Zhuhai Jieli Technology Co.,Ltd." //<=64
#define USER_FMY_MODEL_NAME             "JLtag"//<=64
#define USER_FMY_SERIAL_NUMBER          "86f9c81176d140f3"//=16
#define USER_FMY_PRODUCT_DATA           {0xF8, 0x6A, 0xE4, 0x3A, 0xC6, 0x7A, 0xCC, 0x6A}//=8
#else
//产品商需要填入申请的MFI信息
#define USER_FMY_MANUFACTURER_NAME      "?"
#define USER_FMY_MODEL_NAME             "?"
#define USER_FMY_SERIAL_NUMBER          "?"
#define USER_FMY_PRODUCT_DATA           {?}
#endif

#define USER_FMY_ACESSORY_CATEGROY     FMY_CATEGORY_Finder
#define USER_FMY_TX_POWER_LEVEL        (4)
#define USER_FMY_BATTERY_TYPE          FMNA_BAT_NON_RECHARGEABLE
//===============================================================
//配置解绑后是否保留地址不变，默认是变化的
#define  FMY_MAC_CHANGE_LOCK                          0 // 0--unpair后修改mac，1--unpair后不修改mac






#endif
#endif
