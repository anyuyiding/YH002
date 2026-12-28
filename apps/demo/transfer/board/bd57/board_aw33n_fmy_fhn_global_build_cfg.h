#ifndef CONFIG_BOARD_AW33N_FMY_FHN_POST_BUILD_CFG_H
#define CONFIG_BOARD_AW33N_FMY_FHN_POST_BUILD_CFG_H

/* 改文件只添加和isd_config.ini相关的配置，用以生成isd_config.ini */
/* 其他不相关的配置请勿添加在改文件 */

#ifdef CONFIG_BOARD_AW33N_FMY_FHN

/* Following Macros Affect Periods Of Both Code Compiling And Post-build */

#define CONFIG_DOUBLE_BANK_ENABLE               0       //单双备份选择(若打开了改宏,FLASH结构变为双备份结构，适用于接入第三方协议的OTA， PS: JL-OTA同样支持双备份升级, 需要根据实际FLASH大小同时配置CONFIG_FLASH_SIZE)
#define CONFIG_DB_UPDATE_DATA_GENERATE_EN       0       // generate db_update_data.bin

#define CONFIG_ONLY_GRENERATE_ALIGN_4K_CODE     1    	    //ufw只生成1份4K对齐的代码

#define CONFIG_UPDATE_JUMP_TO_MASK              0   	//配置升级到loader的方式0为直接reset,1为跳转(适用于芯片电源由IO口KEEP住的方案,需要注意检查跳转前是否将使用DMA的硬件模块全部关闭)

//flash size vaule definition
#define FLASH_SIZE_256K							0x40000
#define FLASH_SIZE_512K							0x80000
#define FLASH_SIZE_1M							0x100000
#define FLASH_SIZE_2M							0x200000
#define FLASH_SIZE_4M							0x400000

#define CONFIG_FLASH_SIZE                       FLASH_SIZE_512K    //配置FLASH大小

//存放token信息
#define CONFIG_FINDMY_INFO_ENABLE      		    1		//配置是否支持FINDMY存储

#if CONFIG_FINDMY_INFO_ENABLE

//INI里面有个规则是VM一定会放到最前面
#if(CONFIG_FLASH_SIZE == FLASH_SIZE_256K)
//256K
#define CONFIG_VM_ADDR                          0x3A000 //8K
#define CONFIG_VM_LEAST_SIZE                    0x2000
#define CONFIG_BTIF_ADDR	                    0x3C000 //4k
#define CONFIG_BTIF_LEN		                    0x1000
#define CONFIG_FINDMY_INFO_ADDR	                0x3D000 //config user space
#define CONFIG_FINDMY_INFO_LEN	                0x2000  //need 8K
#define CONFIG_FINDMY_INFO_OPT                  1
#elif(CONFIG_FLASH_SIZE == FLASH_SIZE_512K)
//512k
#define CONFIG_VM_ADDR                          0x7A000 //8K
#define CONFIG_VM_LEAST_SIZE                    0x2000
#define CONFIG_BTIF_ADDR	                    0x7C000 //4k
#define CONFIG_BTIF_LEN		                    0x1000
#define CONFIG_FINDMY_INFO_ADDR	                0x7D000 //config user space
#define CONFIG_FINDMY_INFO_LEN	                0x2000  //need 8K
#define CONFIG_FINDMY_INFO_OPT                  1
#else
//1M
#define CONFIG_VM_ADDR                          0xFA000 //8K
#define CONFIG_VM_LEAST_SIZE                    0x2000
#define CONFIG_BTIF_ADDR	                    0xFC000 //4k
#define CONFIG_BTIF_LEN		                    0x1000
#define CONFIG_FINDMY_INFO_ADDR	                0xFD000 //config user space
#define CONFIG_FINDMY_INFO_LEN	                0x2000  //need 8K
#define CONFIG_FINDMY_INFO_OPT                  1
#endif
#endif

#define UPDATE_V2_EN                            0           // 升级功能使能
#define TESTBOX_BT_UPDATE_EN                    0           // 测试盒升级

#define TESTBOX_UART_UPDATE_EN                  0           // 测试盒串口升级
#if TESTBOX_UART_UPDATE_EN
#define APP_USER_UART_UPDATE_EN                 0           // 自定义串口升级，IO口与测试盒串口一致，不需要配置isd_config.ini文件
#endif
#define TCFG_UART_UPDATE_PORT		            IO_PORTA_00 // 测试盒串口IO口,需与isd_config.ini的UTRX匹配

#define CONFIG_APP_OTA_EN                       0           // 是否支持RCSP升级(JL-OTA)

#define RCSP_HID_UPDATE_TYPE                    0           // rcsp hid 升级

#define HAS_USB_EN                              0
#define HAS_NORFS_EN                            0

#endif

#endif


