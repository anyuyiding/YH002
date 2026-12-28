#ifndef SPPLE_APP_CONFIG_H
#define SPPLE_APP_CONFIG_H

#include "le_common.h"
#include "asm/power/power_defined.h"
#include "board_config.h"

#ifdef CONFIG_RELEASE_ENABLE
#define LIB_DEBUG    0
#else
#define LIB_DEBUG    0
#endif
#define CONFIG_DEBUG_LIB(x)         (x & LIB_DEBUG)

#define CONFIG_DEBUG_ENABLE    //DEBUG总打印,关闭可优化代码空间

#ifdef CONFIG_DEBUG_ENABLE
#define CONFIG_SDK_DEBUG_LOG   //使能输出堆栈,堆,malloc等信息
#endif

//========================
//apps example 选择,只能选1个,要配置对应的board_config.h,配置应用切换时对应选择的应用都要置1
#define CONFIG_APP_LE_TRANS               1 //LE's slave
#define CONFIG_APP_MULTI                  0 //AW33N暂仅支持主机, 待迭代. BLE多机应用，支持2.4g code,支持4主，3主1从，2主2从...
#define CONFIG_APP_NONCONN_24G            0 //2.4G 非连接收发
#define CONFIG_APP_DONGLE                 0 //usb + 蓝牙(ble 主机),PC hid设备, 使用需要配置板级CONFIG_BOARD_AW33N_DONGLE
#define CONFIG_APP_AT_CHAR_COM            0 //AT com 字符串格式命令
#define CONFIG_APP_CUSTOM_DB_UPDATE       0 //自定义双备份升级(串口传输方式), 可用于第三方升级协议接入
#define CONFIG_APP_FINDMY                 0 //FINDMY, 使用需要配置板级CONFIG_BOARD_AW33N_FMY
#define CONFIG_APP_FAST_BOOT_SOFF         0 //rtc唤醒快速开关机，使用需要配置板级CONFIG_BOARD_AW33N_FASTBOOT
#define CONFIG_APP_GOOGLE_FHN             0 //Google fhn, 使用需要配置板级CONFIG_BOARD_AW33N_FHN
#define CONFIG_APP_FMY_FHN_DUAL           0 //Apple fmy和Google fhn双系统应用, 使用需要配置板级CONFIG_BOARD_AW33N_FMY_FHN
#define CONFIG_APP_IDLE                   0 //空闲任务

//========================
//host 和 btctrl 消息池大小
#if (CONFIG_APP_GOOGLE_FHN || CONFIG_APP_FMY_FHN_DUAL)
#define CONFIG_BT_API_MSG_BUFSIZE         (0xa0)//api cmd 消息池大小
#define CONFIG_HOST_MSG_BUFSIZE           (0x200)//0x200,host 消息池大小
#define CONFIG_CTRL_MSG_BUFSIZE           (0x400)//btctrl 消息池大小
#define CFG_BT_MSG_BUFSZIE                (CONFIG_BT_API_MSG_BUFSIZE + CONFIG_HOST_MSG_BUFSIZE + CONFIG_CTRL_MSG_BUFSIZE)
#else
#define CONFIG_BT_API_MSG_BUFSIZE         (0xa0)//api cmd 消息池大小
#define CONFIG_HOST_MSG_BUFSIZE           (0x100)//0x200,host 消息池大小
#define CONFIG_CTRL_MSG_BUFSIZE           (0x100)//btctrl 消息池大小
#define CFG_BT_MSG_BUFSZIE                (CONFIG_BT_API_MSG_BUFSIZE + CONFIG_HOST_MSG_BUFSIZE + CONFIG_CTRL_MSG_BUFSIZE)
#endif

//V5.0 扩展广播/扫描使能
#if (CONFIG_APP_FMY_FHN_DUAL)
#define CONFIG_BT_EXT_ADV_MODE            1 //Apple fmy和Google fhn双系统应用默认使用扩展广播
#else
#define CONFIG_BT_EXT_ADV_MODE            0
#endif

//malloc堆保证预留的大小,根据应用场景可修改
#ifdef CONFIG_CPU_BD47
#define SYS_HEAP_SIZE                     (0x2C0)
#else
#define SYS_HEAP_SIZE                     (0x1000)
#endif

//========================
//支持模式切换需要把两个切换的应用同时使能
#define CONFIG_APP_SWITCH_MODE            1 //0:findmy和google_fhn切换    1:idle和trans切换
//======
#if CONFIG_APP_SWITCH_MODE
//示例只修改idle 跟 TRANS app切换例子,其他app参考移植,配置板级 CONFIG_BOARD_AW33N_DEMO
#define APP_SWITCH_MODE_EN                (CONFIG_APP_LE_TRANS && CONFIG_APP_IDLE)
#define APP_SWITCH_APP_CNT                (CONFIG_APP_LE_TRANS + CONFIG_APP_IDLE)
#else
//示例只修改fmy跟google_fhn切换例子,其他app参考移植,配置板级 CONFIG_BOARD_AW33N_FMY_FHN
#define APP_SWITCH_MODE_EN                (CONFIG_APP_FINDMY && CONFIG_APP_GOOGLE_FHN)
#define APP_SWITCH_APP_CNT                (CONFIG_APP_FINDMY + CONFIG_APP_GOOGLE_FHN)
#endif

//=======================================
#if APP_SWITCH_MODE_EN                    //切模式使能,根据选择切换的应用修改
//2个应用配置
//============
#if CONFIG_APP_SWITCH_MODE
//idle跟trans切换例子,配置板级 CONFIG_BOARD_AW33N_DEMO
#define CONFIG_BLE_HIGH_SPEED             0 //BLE提速模式: 使能DLE+2M, payload要匹配pdu的包长
//#if (CONFIG_BLE_HIGH_SPEED && TCFG_LOWPOWER_LOWPOWER_SEL)
//#error "ram limited, Please close low power if enable high speed"
//#endif
//SDK 应用内存分配,谨慎修改
#define SYS_STACK_SIZE                    (0x700)  //中断堆栈大小
#define USR_STACK_SIZE                    (0x500)  //用户堆栈大小
//bt ram, no bt set 0
#define BT_NK_RAM_SIZE                    (0x200 + CFG_BT_MSG_BUFSZIE)  //nk malloc堆的大小
#define BT_NV_RAM_SIZE                    (0x680)  //nv malloc堆的大小

//蓝牙BLE配置
#define CONFIG_BT_GATT_COMMON_ENABLE       1 //配置使用gatt公共模块
#define CONFIG_BT_SM_SUPPORT_ENABLE        1 //配置是否支持加密
#define CONFIG_BT_GATT_CLIENT_NUM          0 //配置主机client个数 (app not support,应用不支持使能)
#define CONFIG_BT_GATT_SERVER_NUM          1 //配置从机server个数
#define CONFIG_BT_GATT_CONNECTION_NUM      (CONFIG_BT_GATT_SERVER_NUM + CONFIG_BT_GATT_CLIENT_NUM) //配置连接个数

//============
#else
//fmy跟google_fhn切换例子,配置板级 CONFIG_BOARD_AW33N_FMY_FHN
#define CONFIG_BLE_HIGH_SPEED              1 //BLE提速模式: 使能DLE+2M, payload要匹配pdu的包长

//蓝牙BLE配置
#define CONFIG_BT_GATT_COMMON_ENABLE       0 //配置使用gatt公共模块
#define CONFIG_BT_SM_SUPPORT_ENABLE        1 //配置是否支持加密
#define CONFIG_BT_GATT_CLIENT_NUM          0 //配置主机client个数 (app not support,应用不支持使能)
#define CONFIG_BT_GATT_SERVER_NUM          2 //配置从机server个数
#define CONFIG_BT_GATT_CONNECTION_NUM      (CONFIG_BT_GATT_SERVER_NUM + CONFIG_BT_GATT_CLIENT_NUM) //配置连接个数

//debug for sensor's data to uart
#define FMY_DEBUG_SENSOR_TO_UART_ENBALE    0
//debug for test sensor is moving
#define FMY_DEBUG_TEST_MOTION_DETETION     0
//认证测试模式
#define FMY_FMCA_TEST_MODE                 0
//支持pair状态,按键进入或退出测试盒连接模式
#define FMY_SUPPORT_TEST_BOX_MODE          0
//终端产测模式
#define FMY_PRODUCT_TEST_MODE              1

//配置支持UARP功能需要开3个SDK配置: 双备份,OTA ENABLE, OTA_BIN file
#if (CONFIG_DOUBLE_BANK_ENABLE && UPDATE_V2_EN && CONFIG_DB_UPDATE_DATA_GENERATE_EN)
#define FMY_OTA_SUPPORT_CONFIG             1
#else
#define FMY_OTA_SUPPORT_CONFIG             0 //fixed 0
#endif

#define FMY_OTA_PAYLOAD_SIZE               1024// 512 or 1024

//SDK 应用内存分配,谨慎修改
#define SYS_STACK_SIZE                    (0x800)  //中断堆栈大小
#define USR_STACK_SIZE                    (0xF00)  //用户堆栈大小
//bt ram, no bt set 0
#define BT_NK_RAM_SIZE                    (0x200 + CFG_BT_MSG_BUFSZIE)  //nk malloc堆的大小
#define BT_NV_RAM_SIZE                    (0x180)  //nv malloc堆的大小

#endif //#if CONFIG_APP_SWITCH_MODE
//============
#else //#if APP_SWITCH_MODE_EN
//=======================================

//1个应用配置
//========================
#if CONFIG_APP_LE_TRANS
#define CONFIG_BLE_HIGH_SPEED             0 //BLE提速模式,大数据量传输: 使能DLE+2M, payload要匹配pdu的包长
//#if (CONFIG_BLE_HIGH_SPEED && TCFG_LOWPOWER_LOWPOWER_SEL)
//#error "ram limited, Please close low power if enable high speed"
//#endif
//SDK 应用内存分配,谨慎修改
#define SYS_STACK_SIZE                    (0x700)  //中断堆栈大小
#define USR_STACK_SIZE                    (0x500)  //用户堆栈大小
//bt ram, no bt set 0
#define BT_NK_RAM_SIZE                    (0x200 + CFG_BT_MSG_BUFSZIE)  //nk malloc堆的大小
#define BT_NV_RAM_SIZE                    (0x680)  //nv malloc堆的大小

//蓝牙BLE配置
#define CONFIG_BT_GATT_COMMON_ENABLE       1 //配置使用gatt公共模块
#define CONFIG_BT_SM_SUPPORT_ENABLE        1 //配置是否支持加密
#define CONFIG_BT_GATT_CLIENT_NUM          0 //配置主机client个数 (app not support,应用不支持使能)
#define CONFIG_BT_GATT_SERVER_NUM          1 //配置从机server个数
#define CONFIG_BT_GATT_CONNECTION_NUM      (CONFIG_BT_GATT_SERVER_NUM + CONFIG_BT_GATT_CLIENT_NUM) //配置连接个数
//========================
#elif CONFIG_APP_DONGLE
#define CONFIG_BLE_CONNECT_SLOT             0 //BLE高回报率设置, 支持私有协议,所有周期单位为us,适配1k回报率鼠标需要开此宏

#if CONFIG_BLE_CONNECT_SLOT
#define HIGH_REPORT_RATE_1MS                1   //1ms,support dual conn
#define HIGH_REPORT_RATE_2SLOT              0   //2slot,1.25ms,support dual conn
#define HIGH_REPORT_RATE_4SLOT              0   //4slot,2.5ms,support dual conn
#define HIGH_REPORT_RATE_500US              0   //500us,not support dual conn
#endif


#define CONFIG_BT_GATT_CLIENT_NUM          1 // range(1~2)
#define CONFIG_BT_GATT_SERVER_NUM          0

#define CONFIG_BT_GATT_CONNECTION_NUM      (CONFIG_BT_GATT_SERVER_NUM + CONFIG_BT_GATT_CLIENT_NUM)

#define CONFIG_USB_HID_CLASS_NUM          CONFIG_BT_GATT_CLIENT_NUM //USB channel num

//SDK 应用内存分配,谨慎修改
#if CONFIG_BLE_CONNECT_SLOT
#define SYS_STACK_SIZE                    (0x900)  //中断堆栈大小
#else
#define SYS_STACK_SIZE                    (0x700)  //中断堆栈大小
#endif
#define USR_STACK_SIZE                    (0x500)  //用户堆栈大小
//bt ram, no bt set 0
#define BT_NK_RAM_SIZE                    (0x200 + CFG_BT_MSG_BUFSZIE)  //nk malloc堆的大小
#define BT_NV_RAM_SIZE                    (0x680)  //nv malloc堆的大小

#define CONFIG_BT_GATT_COMMON_ENABLE       1
#define CONFIG_BT_SM_SUPPORT_ENABLE        1 //配置是否支持加密
#define CONFIG_BLE_HIGH_SPEED              0 //BLE提速模式,大数据量传输:: 使能DLE+2M, payload要匹配pdu的包长---TODO

//========================
#elif CONFIG_APP_MULTI
#define CONFIG_BLE_CONNECT_SLOT            0 //BLE高回报率设置, 支持私有协议,所有周期单位为us

#define CONFIG_BT_NOCONN_ADV_NUM           0 //range(0~1)
#define CONFIG_BT_NOCONN_SCAN_NUM          0 //range(0~1)

#define CONFIG_BT_GATT_CLIENT_NUM          1 //range(0~4)
#define CONFIG_BT_GATT_SERVER_NUM          0 //range(0~4)

#if (CONFIG_BT_NOCONN_ADV_NUM && CONFIG_BT_GATT_SERVER_NUM)
#error "SERVER && ADV NOT MUTUAL!"
#endif

#if (CONFIG_BT_NOCONN_SCAN_NUM && CONFIG_BT_GATT_CLIENT_NUM)
#error "CLIENT && SCAN NOT MUTUAL!"
#endif

#define CONFIG_BT_GATT_CONNECTION_NUM     (CONFIG_BT_GATT_SERVER_NUM + CONFIG_BT_GATT_CLIENT_NUM)

//#if ((CONFIG_BT_GATT_CONNECTION_NUM + CONFIG_BT_NOCONN_ADV_NUM + CONFIG_BT_NOCONN_SCAN_NUM) > 1) && TCFG_LOWPOWER_LOWPOWER_SEL
//#error "ram limited, please close low power if more than one bt link"
//#endif

#define CONFIG_BT_EXT_CONNECT_LINK_SIZE   (CONFIG_BT_GATT_CONNECTION_NUM) * 0x76C
#define CONFIG_BT_EXT_ADV_LINK_SIZE       (CONFIG_BT_NOCONN_ADV_NUM) * 0x44C
#define CONFIG_BT_EXT_SCAN_LINK_SIZE      (CONFIG_BT_NOCONN_SCAN_NUM) * 0x578

//SDK 应用内存分配,谨慎修改
#if CONFIG_BLE_CONNECT_SLOT
#define SYS_STACK_SIZE                    (0x900)  //中断堆栈大小
#else
#define SYS_STACK_SIZE                    (0x700)  //中断堆栈大小
#endif

#define USR_STACK_SIZE                    (0x500)  //用户堆栈大小
//bt ram, no bt set 0
#define BT_NK_RAM_SIZE                    (0x200 + CFG_BT_MSG_BUFSZIE)  //nk malloc堆的大小
#if ((CONFIG_BT_GATT_CONNECTION_NUM + CONFIG_BT_NOCONN_ADV_NUM + CONFIG_BT_NOCONN_SCAN_NUM) > 1)
#define BT_NV_RAM_SIZE                    (0xA80 + CONFIG_BT_EXT_CONNECT_LINK_SIZE + CONFIG_BT_EXT_ADV_LINK_SIZE + CONFIG_BT_EXT_SCAN_LINK_SIZE)  //nv malloc堆的大小
#else
#define BT_NV_RAM_SIZE                    (0xA80)  //nv malloc堆的大小
#endif

#define CONFIG_BT_GATT_COMMON_ENABLE       1
#define CONFIG_BT_SM_SUPPORT_ENABLE        0
//2.4G模式: 0---ble, 非0---2.4G配对码; !!!主从欲连接,需保持配对码一致
//!!!初始化之后任意非连接时刻修改配对码API:rf_set_conn_24g_coded
#define CFG_USE_24G_CODE_ID_ADV            0
#define CFG_USE_24G_CODE_ID_SCAN           0
#define CFG_RF_24G_CODE_ID_SCAN            (0xAF9A9357) //<=24bits 主机扫描2.4G配对码, 可用void access_addr_generate(u8 *aa);生成
#define CFG_RF_24G_CODE_ID_ADV             (0xAF9A9357) //<=24bits 从机广播2.4G配对码, 可用void access_addr_generate(u8 *aa);生成
#define CONFIG_BLE_HIGH_SPEED              0 //BLE提速模式,大数据量传输:: 使能DLE+2M, payload要匹配pdu的包长

//========================
#elif CONFIG_APP_AT_CHAR_COM
#define CONFIG_BT_GATT_CLIENT_NUM          0//range(0~4)
#define CONFIG_BT_GATT_SERVER_NUM          1//range(0~4)

#define CONFIG_BT_GATT_CONNECTION_NUM      (CONFIG_BT_GATT_SERVER_NUM + CONFIG_BT_GATT_CLIENT_NUM)

//#if (CONFIG_BT_GATT_CONNECTION_NUM  > 1) && TCFG_LOWPOWER_LOWPOWER_SEL
//#error "ram limited, please close low power if more than one bt link"
//#endif

#define CONFIG_BT_EXT_CONNECT_LINK_SIZE   (CONFIG_BT_GATT_CONNECTION_NUM) * 0x76C

//SDK 应用内存分配,谨慎修改
#define SYS_STACK_SIZE                    (0x700)  //中断堆栈大小
#define USR_STACK_SIZE                    (0x500)  //用户堆栈大小
//bt ram, no bt set 0
#define BT_NK_RAM_SIZE                    (0x200 + CFG_BT_MSG_BUFSZIE)  //nk malloc堆的大小
#define BT_NV_RAM_SIZE                    (0x680)  //nv malloc堆的大小



#define CONFIG_BT_GATT_COMMON_ENABLE       1//
#define CONFIG_BT_SM_SUPPORT_ENABLE        0//
#define CONFIG_BLE_HIGH_SPEED              0 //BLE提速模式,大数据量传输:: 使能DLE+2M, payload要匹配pdu的包长
#define TCFG_AUTO_SHUT_DOWN_TIME		   0

//========================
#elif CONFIG_APP_NONCONN_24G

//SDK 应用内存分配,谨慎修改
#define SYS_STACK_SIZE                    (0x700)  //中断堆栈大小
#define USR_STACK_SIZE                    (0x500)  //用户堆栈大小
//bt ram, no bt set 0
#define BT_NK_RAM_SIZE                    (0x200 + CFG_BT_MSG_BUFSZIE)  //nk malloc堆的大小
#define BT_NV_RAM_SIZE                    (0x680)  //nv malloc堆的大小


//配置收发角色
#define CONFIG_TX_MODE_ENABLE              1 //发射器
#define CONFIG_RX_MODE_ENABLE              0 //接收器

#define CONFIG_BT_GATT_COMMON_ENABLE       0
#define CONFIG_BT_SM_SUPPORT_ENABLE        0
#define CONFIG_BT_GATT_CLIENT_NUM          0
#define CONFIG_BT_GATT_SERVER_NUM          0
#define CONFIG_BT_GATT_CONNECTION_NUM      0
#define CONFIG_BLE_HIGH_SPEED              0

//========================
#elif CONFIG_APP_CUSTOM_DB_UPDATE
#undef TCFG_USER_BLE_ENABLE
#define TCFG_USER_BLE_ENABLE              0

//SDK 应用内存分配,谨慎修改
#define SYS_STACK_SIZE                    (0x700)  //中断堆栈大小
#define USR_STACK_SIZE                    (0x500)  //用户堆栈大小
//bt ram, no bt set 0
#define BT_NK_RAM_SIZE                    (0)  //nk malloc堆的大小
#define BT_NV_RAM_SIZE                    (0)  //nv malloc堆的大小

#define CONFIG_BT_GATT_COMMON_ENABLE       0
#define CONFIG_BT_SM_SUPPORT_ENABLE        0
#define CONFIG_BT_GATT_CLIENT_NUM          0
#define CONFIG_BT_GATT_SERVER_NUM          0
#define CONFIG_BT_GATT_CONNECTION_NUM      0
#define CONFIG_BLE_HIGH_SPEED              0

//========================
#elif CONFIG_APP_FINDMY
#define CONFIG_BLE_HIGH_SPEED              1 //BLE提速模式,大数据量传输: 使能DLE+2M, payload要匹配pdu的包长

//蓝牙BLE配置
#define CONFIG_BT_GATT_COMMON_ENABLE       0 //配置使用gatt公共模块
#define CONFIG_BT_SM_SUPPORT_ENABLE        1 //配置是否支持加密
#define CONFIG_BT_GATT_CLIENT_NUM          0 //配置主机client个数 (app not support,应用不支持使能)
#define CONFIG_BT_GATT_SERVER_NUM          2 //配置从机server个数
#define CONFIG_BT_GATT_CONNECTION_NUM      (CONFIG_BT_GATT_SERVER_NUM + CONFIG_BT_GATT_CLIENT_NUM) //配置连接个数

//debug for sensor's data to uart
#define FMY_DEBUG_SENSOR_TO_UART_ENBALE    0
//debug for test sensor is moving
#define FMY_DEBUG_TEST_MOTION_DETETION     0
//认证测试模式
#define FMY_FMCA_TEST_MODE                 0
//支持pair状态,按键进入或退出测试盒连接模式
#define FMY_SUPPORT_TEST_BOX_MODE          0
//终端产测模式
#define FMY_PRODUCT_TEST_MODE              1

//配置支持UARP功能需要开3个SDK配置: 双备份,OTA ENABLE, OTA_BIN file
#if (CONFIG_DOUBLE_BANK_ENABLE && UPDATE_V2_EN && CONFIG_DB_UPDATE_DATA_GENERATE_EN)
#define FMY_OTA_SUPPORT_CONFIG             1
#else
#define FMY_OTA_SUPPORT_CONFIG             0 //fixed 0
#endif

#define FMY_OTA_PAYLOAD_SIZE               1024// 512 or 1024

//SDK 应用内存分配,谨慎修改
#define SYS_STACK_SIZE                    (0x800)  //中断堆栈大小
#define USR_STACK_SIZE                    (0xF00)  //用户堆栈大小
//bt ram, no bt set 0
#define BT_NK_RAM_SIZE                    (0x200 + CFG_BT_MSG_BUFSZIE)  //nk malloc堆的大小
#define BT_NV_RAM_SIZE                    (0x680)  //nv malloc堆的大小

//========================
#elif CONFIG_APP_FAST_BOOT_SOFF
#define TCFG_FAST_BOOT_SOFF               1
#define CONFIG_BLE_HIGH_SPEED             0 //BLE提速模式,大数据量传输: 使能DLE+2M, payload要匹配pdu的包长

//#if (CONFIG_BLE_HIGH_SPEED && TCFG_LOWPOWER_LOWPOWER_SEL)
//#error "ram limited, Please close low power if enable high speed"
//#endif

//SDK 应用内存分配,谨慎修改
#define SYS_STACK_SIZE                    (0x700)  //中断堆栈大小
#define USR_STACK_SIZE                    (0x500)  //用户堆栈大小
//bt ram, no bt set 0
#define BT_NK_RAM_SIZE                    (0x280 + CFG_BT_MSG_BUFSZIE)  //nk malloc堆的大小
#define BT_NV_RAM_SIZE                    (0x680)  //nv malloc堆的大小

//蓝牙BLE配置
#define CONFIG_BT_GATT_COMMON_ENABLE       1 //配置使用gatt公共模块
#define CONFIG_BT_SM_SUPPORT_ENABLE        0 //配置是否支持加密
#define CONFIG_BT_GATT_CLIENT_NUM          0 //配置主机client个数 (app not support,应用不支持使能)
#define CONFIG_BT_GATT_SERVER_NUM          1 //配置从机server个数
#define CONFIG_BT_GATT_CONNECTION_NUM      (CONFIG_BT_GATT_SERVER_NUM + CONFIG_BT_GATT_CLIENT_NUM) //配置连接个数

//========================
#elif CONFIG_APP_GOOGLE_FHN
#define CONFIG_BLE_HIGH_SPEED             0 //BLE提速模式,大数据量传输: 使能DLE+2M, payload要匹配pdu的包长

//SDK 应用内存分配,谨慎修改
#define SYS_STACK_SIZE                    (0x700)  //中断堆栈大小
#define USR_STACK_SIZE                    (0xC00)  //用户堆栈大小
//bt ram, no bt set 0
#define BT_NK_RAM_SIZE                    (0x200 + CFG_BT_MSG_BUFSZIE)  //nk malloc堆的大小
#define BT_NV_RAM_SIZE                    (0x680)  //nv malloc堆的大小

//蓝牙BLE配置
#define CONFIG_BT_GATT_COMMON_ENABLE       0 //配置使用gatt公共模块
#define CONFIG_BT_SM_SUPPORT_ENABLE        0 //配置是否支持加密
#define CONFIG_BT_GATT_CLIENT_NUM          0 //配置主机client个数 (app not support,应用不支持使能)
#define CONFIG_BT_GATT_SERVER_NUM          2 //配置从机server个数
#define CONFIG_BT_GATT_CONNECTION_NUM      (CONFIG_BT_GATT_SERVER_NUM + CONFIG_BT_GATT_CLIENT_NUM) //配置连接个数

//========================
#elif CONFIG_APP_FMY_FHN_DUAL
///Apple fmy和Google fhn双系统应用, 使用需要配置板级CONFIG_BOARD_AW33N_FMY_FHN

#define CONFIG_BLE_HIGH_SPEED              1 //BLE提速模式: 使能DLE+2M, payload要匹配pdu的包长

//蓝牙BLE配置
#define CONFIG_BT_GATT_COMMON_ENABLE       0 //配置使用gatt公共模块
#define CONFIG_BT_SM_SUPPORT_ENABLE        1 //配置是否支持加密
#define CONFIG_BT_GATT_CLIENT_NUM          0 //配置主机client个数 (app not support,应用不支持使能)
#define CONFIG_BT_GATT_SERVER_NUM          2 //配置从机server个数
#define CONFIG_BT_GATT_CONNECTION_NUM      (CONFIG_BT_GATT_SERVER_NUM + CONFIG_BT_GATT_CLIENT_NUM) //配置连接个数

//debug for sensor's data to uart
#define FMY_DEBUG_SENSOR_TO_UART_ENBALE    0
//debug for test sensor is moving
#define FMY_DEBUG_TEST_MOTION_DETETION     0
//认证测试模式
#define FMY_FMCA_TEST_MODE                 0
//支持pair状态,按键进入或退出测试盒连接模式
#define FMY_SUPPORT_TEST_BOX_MODE          0
//终端产测模式
#define FMY_PRODUCT_TEST_MODE              1

//配置支持UARP功能需要开3个SDK配置: 双备份,OTA ENABLE, OTA_BIN file
#if (CONFIG_DOUBLE_BANK_ENABLE && UPDATE_V2_EN && CONFIG_DB_UPDATE_DATA_GENERATE_EN)
#define FMY_OTA_SUPPORT_CONFIG             1
#else
#define FMY_OTA_SUPPORT_CONFIG             0 //fixed 0
#endif

#define FMY_OTA_PAYLOAD_SIZE               1024// 512 or 1024

//SDK 应用内存分配,谨慎修改
#define SYS_STACK_SIZE                    (0x800)  //中断堆栈大小
#define USR_STACK_SIZE                    (0xF00)  //用户堆栈大小
//bt ram, no bt set 0
#define BT_NK_RAM_SIZE                    (0x200 + CFG_BT_MSG_BUFSZIE)  //nk malloc堆的大小
#define BT_NV_RAM_SIZE                    (0xB90)  //nv malloc堆的大小

//========================
#else
#undef TCFG_USER_BLE_ENABLE
#define TCFG_USER_BLE_ENABLE              0

//SDK 应用内存分配,谨慎修改
#define SYS_STACK_SIZE                    (0x500)  //中断堆栈大小
#define USR_STACK_SIZE                    (0x480)  //用户堆栈大小
//bt ram, no bt set 0
#define BT_NK_RAM_SIZE                    (0)  //nk malloc堆的大小
#define BT_NV_RAM_SIZE                    (0)  //nv malloc堆的大小


#define CONFIG_BT_GATT_COMMON_ENABLE       0
#define CONFIG_BT_SM_SUPPORT_ENABLE        0
#define CONFIG_BT_GATT_CLIENT_NUM          0
#define CONFIG_BT_GATT_SERVER_NUM          0
#define CONFIG_BT_GATT_CONNECTION_NUM      0
#define CONFIG_BLE_HIGH_SPEED              0

#endif //#if CONFIG_APP_LE_TRANS

#endif //#if APP_SWITCH_MODE_EN
//*********************************************************************************//
//                                 VM 配置                                         //
//*********************************************************************************//
#ifdef CONFIG_CPU_BD57
#define TCFG_VM_SIZE                        16                      //n kbyte
#define TCFG_VM_INIT_FAST                   0                       //VM快速初始化
#endif

//*********************************************************************************//
//                                 BT 配置                                         //
//*********************************************************************************//
//蓝牙BLE配置

//配置协议栈可支持最大的MTU值(必须>=23,建议<=517),改大注意RAM的消耗
//根据发送数据的包长来配置MTU的大小,DLE模式配置247是最优,payload按244长度发送
#if CONFIG_BLE_HIGH_SPEED
#define ATT_LOCAL_MTU_SIZE        (247) //match one PDU maxsize
#else
#if CONFIG_APP_GOOGLE_FHN
#define ATT_LOCAL_MTU_SIZE        (90) //google fhn at least need.
#else
#define ATT_LOCAL_MTU_SIZE        (67)
#endif
#endif

//根据配置自动计算消耗
#define NEED_NK_RAM_MTU_SIZE      ((ATT_LOCAL_MTU_SIZE+16)*(CONFIG_BT_GATT_CONNECTION_NUM + 1))
#define NEED_NV_RAM_MTU_SIZE      ((ATT_LOCAL_MTU_SIZE+16)* CONFIG_BT_GATT_CONNECTION_NUM)
//sm's ram
#define NEED_BT_SM_RAM_SIZE       (0x200 * CONFIG_BT_SM_SUPPORT_ENABLE)

//phy auto config
#define CONFIG_SET_1M_PHY                 1
#define CONFIG_SET_2M_PHY                 2
#define CONFIG_SET_CODED_S2_PHY           3
#define CONFIG_SET_CODED_S8_PHY           4

#if CONFIG_BLE_HIGH_SPEED
#define CONFIG_BLE_PHY_SET                CONFIG_SET_2M_PHY //SET 2M_PHY for protect
#define PACKET_DATE_LEN                   251
//Change ram
#else
#define CONFIG_BLE_PHY_SET                CONFIG_SET_1M_PHY //default
#define PACKET_DATE_LEN                   27                //default
#endif

#ifndef CONFIG_BLE_CONNECT_SLOT
#define CONFIG_BLE_CONNECT_SLOT            0 //BLE高回报率设置, 支持私有协议
#endif

//#if CONFIG_BT_GATT_CONNECTION_NUM > 4
//#error "SUPPORT MAX IS 4 !!!"
//#endif


//BT_RAM
//根据配置自动计算消耗
#if BT_NK_RAM_SIZE && BT_NV_RAM_SIZE
#define BT_NK_RAM_SIZE_ALL                (BT_NK_RAM_SIZE + NEED_BT_SM_RAM_SIZE + NEED_NK_RAM_MTU_SIZE)
#define BT_NV_RAM_SIZE_ALL                (BT_NV_RAM_SIZE + NEED_BT_SM_RAM_SIZE + NEED_NV_RAM_MTU_SIZE + PACKET_DATE_LEN * (CONFIG_BT_GATT_CONNECTION_NUM*3-2))
#else
#define BT_NK_RAM_SIZE_ALL                BT_NK_RAM_SIZE
#define BT_NV_RAM_SIZE_ALL                BT_NV_RAM_SIZE
#endif


#define MY_MALLOC_SELECT                   1 //1--使用heap_buf malloc, 0--使用nv_ram_malloc

//
// #include "usb_common_def.h"

#include "btcontroller_mode.h"

#include "user_cfg_id.h"



//需要app(BLE)升级要开一下宏定义
#if CONFIG_APP_OTA_EN
#define RCSP_BTMATE_EN                    1
#define UPDATE_MD5_ENABLE                 0
#else
#define RCSP_BTMATE_EN                    0
#define UPDATE_MD5_ENABLE                 0
#endif

#define APP_PRIVATE_PROFILE_CFG

#if CONFIG_BT_EXT_ADV_MODE
#define APP_TO_ALLOW_EXT_ADV
#endif

#if (CONFIG_BT_MODE == BT_NORMAL)
//enable dut mode,need disable sleep(TCFG_LOWPOWER_LOWPOWER_SEL = 0)
// DUT模式选择,二选一有且仅选一种
#define TCFG_NORMAL_SET_DUT_MODE                  0 // DUT测试模式,默认上电进初始化
//正常模式运行后进入dut
#define TCFG_NORMAL_SET_DUT_MODE_API              0 // DUT api 模式,需要自行调用api测试,见ble_test_api.c

#if TCFG_NORMAL_SET_DUT_MODE
#undef  TCFG_LOWPOWER_LOWPOWER_SEL
#define TCFG_LOWPOWER_LOWPOWER_SEL                0

#if TCFG_NORMAL_SET_DUT_MODE
//close key
#undef KEY_AD_EN
#define KEY_AD_EN                                 0

#undef KEY_IO_EN
#define KEY_IO_EN                                 0
#endif
#undef  TCFG_SYS_LVD_EN
#define TCFG_SYS_LVD_EN						      0

#undef UPDATE_V2_EN
#define UPDATE_V2_EN                              0     // 升级功能使能

#undef TESTBOX_BT_UPDATE_EN
#define TESTBOX_BT_UPDATE_EN                      0     // 测试盒升级

#endif //#if TCFG_NORMAL_SET_DUT_MODE

#undef  TCFG_USER_TWS_ENABLE
#define TCFG_USER_TWS_ENABLE                      0     //tws功能使能
#else

#define TCFG_NORMAL_SET_DUT_MODE                  0
#define TCFG_NORMAL_SET_DUT_MODE_API              0

//close key
#undef KEY_AD_EN
#define KEY_AD_EN                                0

#undef KEY_IO_EN
#define KEY_IO_EN                                0

#undef  TCFG_USER_TWS_ENABLE
#define TCFG_USER_TWS_ENABLE                      0     //tws功能使能

#undef  TCFG_USER_BLE_ENABLE
#define TCFG_USER_BLE_ENABLE                      1     //BLE功能使能

#undef  TCFG_AUTO_SHUT_DOWN_TIME
#define TCFG_AUTO_SHUT_DOWN_TIME		          0

#undef  TCFG_SYS_LVD_EN
#define TCFG_SYS_LVD_EN						      0

#undef  TCFG_LOWPOWER_LOWPOWER_SEL
#define TCFG_LOWPOWER_LOWPOWER_SEL                0

#undef TCFG_AUDIO_DAC_LDO_VOLT
#define TCFG_AUDIO_DAC_LDO_VOLT				DACVDD_LDO_2_65V

#undef TCFG_LOWPOWER_POWER_SEL
#define TCFG_LOWPOWER_POWER_SEL				PWR_LDO15

#undef  TCFG_PWMLED_ENABLE
#define TCFG_PWMLED_ENABLE					DISABLE_THIS_MOUDLE

#undef  TCFG_ADKEY_ENABLE
#define TCFG_ADKEY_ENABLE                   DISABLE_THIS_MOUDLE

#undef  TCFG_IOKEY_ENABLE
#define TCFG_IOKEY_ENABLE					DISABLE_THIS_MOUDLE

#undef TCFG_TEST_BOX_ENABLE
#define TCFG_TEST_BOX_ENABLE			    0

#undef TCFG_AUTO_SHUT_DOWN_TIME
#define TCFG_AUTO_SHUT_DOWN_TIME	        0

#undef TCFG_POWER_ON_NEED_KEY
#define TCFG_POWER_ON_NEED_KEY		        0

// #undef TCFG_UART0_ENABLE
// #define TCFG_UART0_ENABLE					DISABLE_THIS_MOUDLE

#undef UPDATE_V2_EN
#define UPDATE_V2_EN                            0      // 升级功能使能

#undef TESTBOX_BT_UPDATE_EN
#define TESTBOX_BT_UPDATE_EN                    0      // 测试盒升级

#endif

//需要app(BLE)升级
#if CONFIG_APP_OTA_EN
#ifdef CONFIG_CPU_BD57
#define SYS_STACK_SIZE_ALL                (SYS_STACK_SIZE + 0x400)  //中断堆栈大小
#define USR_STACK_SIZE_ALL                (USR_STACK_SIZE + 0x100)      //user堆栈大小
#else
#define SYS_STACK_SIZE_ALL                (SYS_STACK_SIZE + 0x200)  //中断堆栈大小
#define USR_STACK_SIZE_ALL                (USR_STACK_SIZE + 0)      //user堆栈大小
#endif
#else
#if TCFG_NORMAL_SET_DUT_MODE || TCFG_NORMAL_SET_DUT_MODE_API
#define SYS_STACK_SIZE_ALL                SYS_STACK_SIZE + 0x32
#else
#define SYS_STACK_SIZE_ALL                SYS_STACK_SIZE
#endif
#define USR_STACK_SIZE_ALL                USR_STACK_SIZE
#endif

#if UPDATE_V2_EN && CONFIG_DOUBLE_BANK_ENABLE && defined(ROM_SECURE_BOOT)
#undef USR_STACK_SIZE_ALL
#define USR_STACK_SIZE_ALL                (USR_STACK_SIZE + 0x200)      //user堆栈大小
#endif


#define BT_FOR_APP_EN                     0

//需要app(BLE)升级要开一下宏定义
#if CONFIG_APP_OTA_EN
#define RCSP_BTMATE_EN                    1
#define UPDATE_MD5_ENABLE                 0
#else
#define RCSP_BTMATE_EN                    0
#define UPDATE_MD5_ENABLE                 0
#endif

#if TCFG_CLOCK_OSC_1PIN_EN && TCFG_LOWPOWER_LOWPOWER_SEL
#error "CLOCK_OSC_1PIN_EN and LOWPOWER_LOWPOWER_SEL NO MATCH"
#endif

#if (TCFG_CLOCK_SYS_HZ == 160000000) && (TCFG_CLOCK_SYS_PLL_HZ != 240000000)
#error "sys pll must set 240M if used sys clock 160M !!"
#endif

/*
#ifdef CONFIG_SDFILE_ENABLE
#define SDFILE_DEV				"sdfile"
#define SDFILE_MOUNT_PATH     	"mnt/sdfile"

#if (USE_SDFILE_NEW)
#define SDFILE_APP_ROOT_PATH       	SDFILE_MOUNT_PATH"/app/"  //app分区
#define SDFILE_RES_ROOT_PATH       	SDFILE_MOUNT_PATH"/res/"  //资源文件分区
#else
#define SDFILE_RES_ROOT_PATH       	SDFILE_MOUNT_PATH"/C/"
#endif

#endif
*/

#define CONFIG_BT_RX_BUFF_SIZE  (0)
#define CONFIG_BT_TX_BUFF_SIZE  (0)

#define FLOW_CONTROL             0  //AT 字符串口流控

#ifndef TCFG_GSENSOR_ENABLE
#define TCFG_GSENSOR_ENABLE      0 //findmy应用-若未定义则define为0
#endif

#ifndef TCFG_SC7A20_EN
#define TCFG_SC7A20_EN           0 //findmy应用-若未定义则define为0
#endif

#ifndef TCFG_MSA310_EN
#define TCFG_MSA310_EN           0 //findmy应用-若未定义则define为0
#endif

#ifndef FMY_PRODUCT_TEST_MODE
#define FMY_PRODUCT_TEST_MODE    0 //findmy应用-若未定义则define为0
#endif

#endif

#ifndef TCFG_FAST_BOOT_SOFF
#define TCFG_FAST_BOOT_SOFF               0
#endif
