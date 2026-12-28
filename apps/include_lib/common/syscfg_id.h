#ifndef _SYSCFG_ID_H_
#define _SYSCFG_ID_H_

#include "typedef.h"

#include "list.h"
#include "dev_mg/ioctl_cmds.h"
#include "device/ioctl.h"

extern const int FLASH_ALIGNED_MODE; // 对齐。

#define   CFG_BT_IDX_NUM        4
struct btif_item {
    u16 id;
    u16 data_len;
};

//=================================================================================//
//                             用户自定义配置项[1 ~ 49]                            //
//=================================================================================//
#define 	CFG_USER_DEFINE_BEGIN		1
/*用户请在 user_cfg_id.h 定义*/
#define 	CFG_USER_DEFINE_END			49

//=================================================================================//
//                             只存VM配置项[50 ~ 99]                         	   //
//=================================================================================//
#define 	CFG_STORE_VM_ONLY_BEGIN		50
// #define     AT_CHAR_DEV_NAME            51
#define 	CFG_STORE_VM_ONLY_END		99

//=================================================================================//
//         可以存于VM, sys_cfg.bin(默认值)和BTIF区域的配置项[100 ~ 127]            //
//		   (VM支持扩展到511)    												   //
//=================================================================================//
#define 	CFG_STORE_VM_BIN_BTIF_BEGIN	100
#define 	CFG_STORE_VM_BIN_BTIF_END	(VM_ITEM_MAX_NUM - 1) //在app_cfg文件中配置128/256

#define 	CFG_STORE_BIN_ONLY_BEGIN	512
#define 	CFG_STORE_BIN_ONLY_END		700

typedef enum {
    SYSMEM_INDEX_DEMO           = 0,

    //=================================================================================//
    //                case 应用层开发使用范围,存VM配置项[1 ~ 49]                       //
    //                id 分配详见各自demo应用的 user_cfg_id.h 文件定义
    //=================================================================================//

    //================================================================================//
    //                          系统lib使用，预留50个id，不可修改顺序                 //
    //================================================================================//
    CFG_BT_TRIM_INFO            = 50,
    VM_BLE_LOCAL_INFO           = 51,
    CFG_BT_FRE_OFFSET           = 52,
    VM_PMU_VOLTAGE              = 53,

    VM_OSC_1PIN_LRC             = 54,//单脚osc牵引

    VM_RTC_SYS_TIME             = 55,

    //================================================================================//
    //                              sdk保留配置项:100~128                             //
    //================================================================================//
    CFG_BLE_MODE_INFO 		   = 100,
    CFG_TWS_LOCAL_ADDR,

    //=========== btif & cfg_tool.bin & vm ============//
    CFG_BT_NAME,
    CFG_BT_MAC_ADDR,
    // VM_GMA_ALI_PARA				,
    // VM_DMA_RAND					,
    // VM_TME_AUTH_COOKIE			,
    VM_BLE_REMOTE_DB_INFO,
    VM_BLE_REMOTE_DB_00,
    VM_BLE_REMOTE_DB_01,
    VM_BLE_REMOTE_DB_02,
    VM_BLE_REMOTE_DB_03,
    VM_BLE_REMOTE_DB_04,
    VM_BLE_REMOTE_DB_05,
    VM_BLE_REMOTE_DB_06,
    VM_BLE_REMOTE_DB_07,
    VM_BLE_REMOTE_DB_08,
    VM_BLE_REMOTE_DB_09,
    //蓝牙类配置项[]
    CFG_BT_RF_POWER_ID			,
    CFG_LRC_ID   				,
    CFG_DAC_DTB,
    CFG_MC_BIAS,
    VM_UPDATE_FLAG,
    CFG_CHARGE_ID,
    CFG_LOWPOWER_V_ID,
    CFG_AUTO_OFF_TIME_ID,
    CFG_KEY_MSG_ID,
    //时钟:
    VM_ID_XOSC_TRIM,
    VM_ID_LRC24M_TRIM,
} SYSMEM_INDEX;

#define   CFG_GROUP_VOTP        (0x01<< 24)     //FLASH 虚拟OTP，通过INI文件分配大小,flash 配置了写保护后，才会变成不可擦写
// #define   CFG_GROUP_OTP         (0x02<< 24)     //FLASH 提供的物理OTP区域，不同芯片容量不同
// #define   CFG_GROUP_VM          (0x03<< 24)     //FLASH 提供的VM区域

// votp区域
#define     CFG_VOTP_CFG_GROUP_START     (0xD00)
#define     CFG_VOTP_CFG_GROUP_END       (0xE00 - 1)
#define     CFG_VOTP_GROUP_START         (0xE00)
#define     CFG_VOTP_GROUP_END           (0xF00 - 1)
#define     CFG_VOTP_EFUSE_GROUP_START   (0xF00)
#define     CFG_VOTP_EFUSE_GROUP_END     (0x1000 - 1)

#define     VOTP_CFG_ITEM_ID(USER_ID)    ((USER_ID & 0xFF) | CFG_VOTP_CFG_GROUP_START)
#define     VOTP_ITEM_ID(USER_ID)        ((USER_ID & 0xFF) | CFG_VOTP_GROUP_START)
#define     VOTP_EFUSE_ITEM_ID(USER_ID)  ((USER_ID & 0xFF) | CFG_VOTP_EFUSE_GROUP_START)

//存储在虚拟OTP区域,只能写一次
enum votp_id {
    CFG_ID_VOTP_FLASH_INFO_V1 = CFG_GROUP_VOTP,
    CFG_ID_VOTP_FLASH_INFO_V2,
    CFG_ID_VOTP_CALIBRATION,   //校准信息
    CFG_ID_VOTP_CALIBRATION_1, //备用校准信息1
    CFG_ID_VOTP_CALIBRATION_2, //备用校准信息2
    //user votp id
};

struct syscfg_operataions {
    int (*init)(void);
    int (*check_id)(u16 item_id);
    int (*read)(u16 item_id, void *buf, u16 len);
    int (*write)(u16 item_id, const void *buf, u16 len);
    int (*dma_write)(u16 item_id, const void *buf, u16 len);
    int (*read_string)(u16 item_id, u8 *buf, u16 len, u8 ver);
    u8 *(*ptr_read)(u16 item_id, u16 *len);
};

#define REGISTER_SYSCFG_OPS(cfg, pri) \
	const struct syscfg_operataions cfg SEC_USED(.syscfg.pri.ops)

int sysmem_init_api(u32 mem_addr, u32 mem_size);
int sysmem_read_api(u32 id, u8 *data_buf, u16 len);
int sysmem_write_api(u32 id, u8 *data_buf, u16 len);
void sysmem_pre_erase_api(void);

// 蓝牙vm使用接口
int syscfg_write(u16 item_id, const void *buf, u16 len);
int syscfg_read(u16 item_id, void *buf, u16 len);

/* --------------------------------------------------------------------------*/
/**
 * @brief 以dma的方式写入对应配置项的内容, 请注意buf地址需要按照4byte对齐
 *
 * @param  [in] item_id 配置项ID号
 * @param  [in] buf 用于存储write数据内容
 * @param  [in] len buf的长度(byte), buf长度必须大于等于write数据长度
 *
 * @return 1)执行正确: 返回值等于实际上所读到的数据长度(大于0);
 *         2)执行错误: 返回值小于等于0, 小于0表示相关错误码;
 */
/* --------------------------------------------------------------------------*/
int syscfg_dma_write(u16 item_id, const void *buf, u16 len);

/* --------------------------------------------------------------------------*/
/**
 * @brief 读取同一个配置项存在多份数据中的某一份数据, ver读取表示第几份数据, ver从 0 开始;
 * @brief 典型应用: 读取配置项CFG_BT_NAME中多个蓝牙名中的某一个蓝牙名;
 *
 * @param  [in] item_id 配置项ID号
 * @param  [in] buf 用于存储read数据内容
 * @param  [in] len buf的长度(byte), buf长度必须大于等于read数据长度
 * @param  [in] ver 读取表示第几份数据
 *
 * @return 1)执行正确: 返回值等于实际上所读到的数据长度(大于0);
 *         2)执行错误: 返回值小于等于0, 小于0表示相关错误码;
 */
/* --------------------------------------------------------------------------*/
int syscfg_read_string(u16 item_id, void *buf, u16 len, u8 ver);

/* --------------------------------------------------------------------------*/
/**
 * @brief 获取配置项的地址
 * @brief 注: 只支持cfg_tools.bin文件中的配置项读取
 * @param  [in] item_id 配置项ID号
 * @param  [out] len 配置项长度
 *
 * @return 配置项地址指针(可以用cpu直接访问);
 */
/* --------------------------------------------------------------------------*/
u8 *syscfg_ptr_read(u16 item_id, u16 *len);


int syscfg_read_item(u16 cfg_id, u8 item, void *buf, u16 len);

int syscfg_tools_init(void);



#endif

