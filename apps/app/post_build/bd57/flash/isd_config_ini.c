#include "board_config.h"
[EXTRA_CFG_PARAM]
CHIP_NAME = AW33N; //8
ENTRY = 0x8000100; //程序入口地址
PID = AW33N; //长度16byte,示例：芯片封装_应用方向_方案名称
VID = 0.01;
RESERVED_OPT = 0;
BOOT_HEAD_ALIGN = 3;
SDK_VERSION = AW33N_V0.0.1;
UFW_ELEMENT = 0x10, 0x1;
REMOTE_FLASH_PARAMS = YES;

BR22_TWS_VERSION = 0; //default fw version

#ifdef CONFIG_FLASH_SIZE
FLASH_SIZE = CONFIG_FLASH_SIZE;     //flash_size cfg
#else
FLASH_SIZE = 0x80000;
#endif

#if CONFIG_DOUBLE_BANK_ENABLE
BR22_TWS_DB = YES;  //dual bank flash framework enable
#if CONFIG_DB_UPDATE_DATA_GENERATE_EN
DB_UPDATE_DATA = YES; //generate db_update_data.bin
#endif
#else
NEW_FLASH_FS = YES; //enable single bank flash framework
#endif              //CONFIG_DOUBLE_BANK_ENABLE

#if CONFIG_ONLY_GRENERATE_ALIGN_4K_CODE
FORCE_4K_ALIGN = YES; // force aligin with 4k bytes
SPECIAL_OPT = 0; // only generate on flash.bin
#endif

/* #DOWNLOAD_MODEL=SERIAL; */
DOWNLOAD_MODEL = usb;
SERIAL_DEVICE_NAME = JlVirtualJtagSerial;
SERIAL_BARD_RATE = 1000000;
SERIAL_CMD_OPT = 2;
SERIAL_CMD_RATE = 100;// [n * 10000]
SERIAL_CMD_RES = 0;
SERIAL_INIT_BAUD_RATE = 9600;
LOADER_BAUD_RATE = 1000000;
LOADER_ASK_BAUD_RATE = 1000000;
BEFORE_LOADER_WAIT_TIME = 150;
SERIAL_SEND_KEY = YES;
SERIAL_TRY_MAX = 3;
SERIAL_IOCTL_WAIT_TIME = 500;
OTP_CFG_SIZE = 256;
[BURNER_PASSTHROUGH_CFG]
FLASH_WRITE_PROTECT = YES;

[CHIP_VERSION]
SUPPORTED_LIST = D, I, J, K, L;

/* #####################################################    UBOOT配置项，请勿随意调整顺序    ################################################## */
[SYS_CFG_PARAM]
/* #data_width[0 1 2 3 4] 3的时候uboot自动识别2或者4线 */
/* #clk [0-255] */
/* #mode: */
/* #	  0 RD_OUTPUT,		 1 cmd 		 1 addr  */
/* #	  1 RD_I/O,   		 1 cmd 		 x addr */
/* #	  2 RD_I/O_CONTINUE] no_send_cmd x add */
/* #port: */
/* #	  0  优先选A端口  CS:PD3  CLK:PD0  D0:PD1  D1:PD2  D2:PB7  D3:PD5 */
/* #	  1  优先选B端口  CS:PA13 CLK:PD0  D0:PD1  D1:PA14 D2:PA15 D3:PD5 */
SPI = 2_4_1_0;
/* #OSC=btosc; */
/* #OSC_FREQ=12MHz; #[24MHz 12MHz] */
/* #SYS_CLK=24MHz;	#[48MHz 24MHz] */
#if TCFG_CLOCK_OSC_1PIN_EN
OSC_1PIN = 1; //单脚晶振
#endif
#if CONFIG_PLL_SOURCE_USING_LRC
PLL_SRC = LRC;
#endif
UTTX = PA04; //uboot串口tx
UTBD = 2000000; //uboot串口波特率
UTRX = PA00;
#if CONFIG_UPDATE_JUMP_TO_MASK
LATCH_IO = PA00 & 0
#endif

/* 串口升级[PB00 PB05 PA05] */
/* #RESET=PB01_00_0;	//port口_长按时间_有效电平（长按时间有00、01、02、04、08三个值可选，单位为秒，当长按时间为00时，则关闭长按复位功能。） */
/*  */
/* # 外部FLASH 硬件连接配置 */
/* #EX_FLASH=PC03_1A_NULL;	//CS_pin / spi (0/1/2) /port(A/B) / power_io */
/* #EX_FLASH_IO=2_PC01_PC02_PC04_PC05_PC00;	//data_width / CLK_pin / DO_pin / DI_pin / D2_pin / D3_pin   当data_width为4的时候，D2_pin和D3_pin才有效 */
/*  */
/* #0:disable */
/* #1:PA9 PA10  */
/* #2:USB */
/* #3:PB1 PB2 */
/* #4:PB6 PB7 */
/*  */
/* #sdtap=2; */
/* #是否支持认证码 0：不支持 1：支持 */

AUTH_CODE = 0;

[FW_ADDITIONAL]
#if UPDATE_V2_EN || CONFIG_APP_OTA_EN
FILE_LIST = (file = ota.bin: type = 100);
#endif

/* ################################################################################################################################################# */
/*  */
/*  */
/*  */
/* ########flash空间使用配置区域############################################### */
/* #PDCTNAME:    产品名，对应此代码，用于标识产品，升级时可以选择匹配产品名 */
/* #BOOT_FIRST:  1=代码更新后，提示APP是第一次启动；0=代码更新后，不提示 */
/* #UPVR_CTL：   0：不允许高版本升级低版本   1：允许高版本升级低版本 */
/* #XXXX_ADR:    区域起始地址	AUTO：由工具自动分配起始地址 */
/* #XXXX_LEN:    区域长度		CODE_LEN：代码长度 */
/* #XXXX_OPT:    区域操作属性 */
/* # */
/* # */
/* # */
/* #操作符说明  OPT: */
/* #	0:  下载代码时擦除指定区域 */
/* #	1:  下载代码时不操作指定区域 */
/* #	2:  下载代码时给指定区域加上保护 */
/* ############################################################################ */
#ifndef CONFIG_VM_ADDR
#define CONFIG_VM_ADDR          0
#endif

#ifndef CONFIG_VM_LEAST_SIZE
#define CONFIG_VM_LEAST_SIZE    0x2000
#endif

#ifndef CONFIG_VM_OPT
#define CONFIG_VM_OPT           0
#endif

#ifndef CONFIG_BTIF_ADDR
#define CONFIG_BTIF_ADDR       AUTO
#endif

#ifndef CONFIG_BTIF_LEN
#define CONFIG_BTIF_LEN        0x1000
#endif

#ifndef CONFIG_BTIF_OPT
#define CONFIG_BTIF_OPT       0
#endif

#ifndef CONFIG_PRCT_ADDR
#define CONFIG_PRCT_ADDR      0
#endif

#ifndef CONFIG_PRCT_LEN
#define CONFIG_PRCT_LEN       CODE_LEN
#endif

#ifndef CONFIG_PRCT_OPT
#define CONFIG_PRCT_OPT       2
#endif

#ifndef CONFIG_EXIF_ADDR
#define CONFIG_EXIF_ADDR      AUTO
#endif

#ifndef CONFIG_EXIF_LEN
#define CONFIG_EXIF_LEN       0x1000
#endif

#ifndef CONFIG_EXIF_OPT
#define CONFIG_EXIF_OPT       1
#endif

[RESERVED_CONFIG]
BTIF_ADR = CONFIG_BTIF_ADDR;
BTIF_LEN = CONFIG_BTIF_LEN;
BTIF_OPT = CONFIG_BTIF_OPT;

PRCT_ADR = CONFIG_PRCT_ADDR;
PRCT_LEN = CONFIG_PRCT_LEN;
PRCT_OPT = CONFIG_PRCT_OPT;

/*vm存放升级loader等,VM_ADR设为0则可根据代码剩余空间配置大小,而不是LEN配置*/
VM_ADR = CONFIG_VM_ADDR;
VM_LEN = CONFIG_VM_LEAST_SIZE;
VM_OPT = CONFIG_VM_OPT;

/*手机OTA升级,单备份模式,预留空间传参递给loader; */
#if (CONFIG_APP_OTA_EN && !CONFIG_DOUBLE_BANK_ENABLE)
EXIF_ADR = CONFIG_EXIF_ADDR;
EXIF_LEN = CONFIG_EXIF_LEN;
EXIF_OPT = CONFIG_EXIF_OPT;
#endif

[RESERVED_EXPAND_CONFIG]
#ifdef CONFIG_FINDMY_INFO_ENABLE
#if CONFIG_FINDMY_INFO_ENABLE && CONFIG_ONLY_GRENERATE_ALIGN_4K_CODE
FINDMY_ADR = CONFIG_FINDMY_INFO_ADDR;
FINDMY_LEN = CONFIG_FINDMY_INFO_LEN;
FINDMY_OPT = CONFIG_FINDMY_INFO_OPT;

[FW_ADDITIONAL]
FILE_LIST = (file = file_authrunFindmyAW33N.tkn: type = 0xec)
#endif
#endif

[BURNER_CONFIG]
SIZE = 32;

[BURNER_OPTIONS]
#if TCFG_CLOCK_OSC_1PIN_EN
XOSC_PIN_MODE = single
#else
XOSC_PIN_MODE = double
#endif

[TOOL_CONFIG]
1TO2_MIN_VER = 2.28.5;
1TO8_MIN_VER = 3.1.31;

[MASTER_CONFIG_OPTIONS]
//https://doc.zh-jieli.com/Tools/zh-cn/mass_prod_tools/common_function/set_burn_tool_master_option.html#
EN_ACT = FALSE;
LVD_RST_EN = TRUE;
/*{"1.6v","1.7v","1.8v","1.9v","2.0v","2.1v","2.2v","2.3v","2.4v","2.5v","2.6v"}*/
LVD_ACT = FALSE;
LVD_LEVEL = 1.8v;
/*{"2.1v","2.2v","2.3v","2.4v","2.5v","2.6v","2.7v","2.8v","2.9v","3.0v","3.1v","3.2v","3.3v","3.4v","3.5v","3.6v"}*/
IOV_ACT = FALSE;
IOVDD_LEVEL = 3.3v;
MCLR_EN = FALSE;//TRUE;
FAST_PU_DIS = TRUE;
//PINR_IO_ENABLE = FALSE;//TRUE;
//MASKROM_SOFTWARE_USE = TRUE;

[SM1_OTA_CFG]
#if CONFIG_DOUBLE_BANK_ENABLE
COMPRESS_EN = 0;
#endif

