#include "flash_wp.h"
#include "flash_init.h"
#include "tick_timer_driver.h"
#include "device.h"
#include "vfs.h"
#include "msg.h"
#include "sys_memory.h"
#include "vm_sfc.h"
#include "my_malloc.h"
#include "boot.h"
#include "app_config.h"
#include "cfg_bin.h"
#include "crc16.h"
#if HAS_NORFS_EN
#include "nor_fs.h"
#endif

#define LOG_TAG_CONST       NORM
#define LOG_TAG             "[cfg_bin]"
#include "log.h"
#define LOG_ERROR_ENABLE
#define LOG_DEBUG_ENABLE
#define LOG_INFO_ENABLE
/* #define LOG_DUMP_ENABLE */
#define LOG_CLI_ENABLE

#define  SYSCFG_DEFAULT_BIN_PATH    "mnt/sdfile/res/cfg_tool.bin"  //默认配置项文件


u8 *cfg_bin_get_sfc_data_ptr(void)
{
    struct vfs_attr attr;

    FILE *fp = NULL;
    //打开文件
    fp = fopen(SYSCFG_DEFAULT_BIN_PATH, "r"); //字符: mnt/sdfile/app/ 固定; 字符user对应ini文件里配置的名称
    if (fp) {
        log_info("open succ");
    } else {
        ASSERT(0, "open cfg_bin fail!!!");
    }

    //获取文件属性, fszie: 区域大小, sclust: 区域地址;
    fget_attrs(fp, &attr);
    fclose(fp);

    log_info("sclust= %08x,size= %04x", attr.sclust, attr.fsize);
    return (u8 *)(attr.sclust);

}
