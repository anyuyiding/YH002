
#pragma bss_seg(".init.data.bss")
#pragma data_seg(".init.data")
#pragma const_seg(".init.text.const")
#pragma code_seg(".init.text")
#pragma str_literal_override(".init.text.const")

#include "init.h"
#include "tick_timer_driver.h"
#include "device.h"
#include "vfs.h"
#include "msg.h"
#include "my_malloc.h"
/* #include "init_app.h" */
#include "sys_timer.h"
#include "flash_init.h"
#include "flash_wp.h"
#include "app_power_mg.h"
#include "adc_dtemp_alog.h"
#include "app_config.h"
#include "cfg_bin.h"
#include "user_cfg.h"
#include "tzflash_api.h"

//TODO
#if 0//TESTBOX_UART_UPDATE_EN
#include "testbox_uart_update.h"
#endif

#define LOG_TAG_CONST       NORM
#define LOG_TAG             "[init]"
#include "log.h"


void system_init(void)
{

    /* sys_timer_init(); */
    /* tick_timer_init(); */
    tick_timer_set_state(STATE_SFC);
    message_init();
    event_pool_init();
    /* app_system_init(); */
    devices_init_api();

    int protect_addr = 0;
#if defined(ROM_SECURE_BOOT)// || defined(USE_TZFLASH_CODE)
    struct vm_info vm = {0};
    //bd57
    extern void sdfile_get_vm_info(struct vm_info * arg);
    sdfile_get_vm_info(&vm);
    protect_addr = vm.vm_saddr;
#else
    //bd47
    extern struct vfs_attr *get_vm_attr_p(void);
    protect_addr = get_vm_attr_p()->sclust;
#endif
    protect_addr = tzflash_set_write_protect(1, 0, protect_addr);//保护0~vm_addr, //写保护耗时较多
    protect_addr = protect_addr < 0 ? 0 : protect_addr;
    log_info("tzflash wp end addr:%dkbyte", protect_addr / 1024);

    /* power_scan */
    app_power_init();
    //温度trim初始化
    trim_timer_add();

    log_info(">>>AW3XXN_SDK INFO: %x,%d,time:%s,%s<<<", SDK_VERSION_CFG_DEFINE, SDK_VERSION_DATE_DEFINE,
             __DATE__, __TIME__);

    cfg_bin_init();
    cfg_file_parse(0);

    //TODO
#if UPDATE_V2_EN
    //升级初始化
    int app_update_init(void);
    log_info(">>>[test update]......\n");
    app_update_init();

    /* #if TESTBOX_UART_UPDATE_EN */
    /*     #<{(| 测试盒串口升级 |)}># */
    /*     testbox_uart_update_init(); */
    /* #endif */

    //TODO
#if 0//CONFIG_APP_OTA_EN
    extern void rcsp_init();
    rcsp_init();
#endif

#endif


}

