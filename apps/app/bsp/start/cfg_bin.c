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
#include "tzflash.h"

#define LOG_TAG_CONST       NORM
#define LOG_TAG             "[cfg_bin]"
#include "log.h"
#define LOG_ERROR_ENABLE
#define LOG_DEBUG_ENABLE
#define LOG_INFO_ENABLE
/* #define LOG_DUMP_ENABLE */
#define LOG_CLI_ENABLE


extern void swapX(const uint8_t *src, uint8_t *dst, int len);

/*****************mac+crc*******************/
/*
 *start addr:reserved area last 256 byte
  data start:start addr + 64 byte
 * */

static void get_btif_mac_data(u8 *reserve_bt_mac)
{
    u8 read_buf[8];
    void *device = 0;

    u32 cfg_reserve = boot_info.flash_size - RESERVED_MAC_ADDR_OFFSET;
    tzflash_read(device, read_buf, 8, cfg_reserve);
    swapX(read_buf, reserve_bt_mac, 6);
    log_info("cfg addr: 0x%x >>> ", cfg_reserve);
    put_buf(reserve_bt_mac, 6);
    return;
}

//检查全0 和 全FF
static bool check_btif_mac_area(u8 *addr_info)
{
    const u8 mac_buf_tmp[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
    const u8 mac_buf_tmp2[6] = {0, 0, 0, 0, 0, 0};

    if (!memcmp(addr_info, mac_buf_tmp, 6)) {
        return false;
    }

    if (!memcmp(addr_info, mac_buf_tmp2, 6)) {
        return false;
    }
    return true;
}

int cfg_bin_init(void)
{
    int ret = 0;

    u8 *addr = cfg_bin_get_sfc_data_ptr();

    // 找到cfg_tool.bin中BT对应的ble_name、mac_addr、rf_power
    u8 ble_name[32], mac_addr[6], rf_power;

    // 读取 bin 文件数据
    u8 bin_ble_name[32], bin_mac_addr[6], bin_rf_power;
    memcpy(bin_ble_name, (void *)(addr + CFGBIN_BLE_NAME_OFFSET), 32);
    memcpy(bin_mac_addr, (void *)(addr + CFGBIN_MAC_ADDR_OFFSET), 6);
    memcpy(&bin_rf_power, (void *)(addr + CFGBIN_RF_POWER_OFFSET), 1);

    // 对比并更新 BLE Name
    memset(ble_name, 0xaa, 32);
    ret = syscfg_read(CFG_BT_NAME, ble_name, 32);
    if (ret != 32 || memcmp(ble_name, bin_ble_name, 32) != 0) {
        ret = syscfg_write(CFG_BT_NAME, bin_ble_name, 32);
        log_info("vm update ble_name: %d\n", ret);
    } else {
        log_info("ble_name is consistent, no update needed\n");
    }

    // 对比并更新 RF Power
    rf_power = 0xaa;
    ret = syscfg_read(CFG_BT_RF_POWER_ID, &rf_power, 1);
    if (bin_rf_power > 5) {
        log_info("bin_rf_power out of range (%d), setting to 5\n", bin_rf_power);
        bin_rf_power = 5;
    }

    if (ret != 1 || rf_power != bin_rf_power) {
        ret = syscfg_write(CFG_BT_RF_POWER_ID, &bin_rf_power, 1);
        log_info("vm update rf_power: %d\n", ret);
    } else {
        log_info("rf_power is consistent, no update needed\n");
    }

    // 对比并更新 MAC Address

    u8 reserved_mac_addr[6];
    get_btif_mac_data(reserved_mac_addr);
    // 获取预留区中的烧录的mac地址
    u8 reserved_ret = check_btif_mac_area(reserved_mac_addr);
    memset(mac_addr, 0x00, 6);
    ret = syscfg_read(CFG_BT_MAC_ADDR, mac_addr, 6);

    if (reserved_ret) {
        log_info("use reserved mac");

        if (memcmp(mac_addr, reserved_mac_addr, 6) != 0) {
            log_info("vm mac_addr inconsistent, update with reserved mac");
            syscfg_write(CFG_BT_MAC_ADDR, reserved_mac_addr, 6);
        } else {
            log_info("mac_addr is consistent, no update needed\n");
        }
    } else {
        u8 read_mac_bin = check_btif_mac_area(bin_mac_addr);
        if (read_mac_bin) {
            if (memcmp(mac_addr, bin_mac_addr, 6) != 0) {
                log_info("vm mac_addr inconsistent, update with bin mac");
                syscfg_write(CFG_BT_MAC_ADDR, bin_mac_addr, 6);
            } else {
                log_info("mac_addr is consistent, no update needed\n");
            }

        } else {
            log_info("use make mac");
        }
    }

    // 打印最终的 mac_addr
    memset(mac_addr, 0x00, 6);
    syscfg_read(CFG_BT_MAC_ADDR, mac_addr, 6);
    log_info("vm read final mac_addr:");
    log_info_hexdump(mac_addr, 6);

    return 0;
}
