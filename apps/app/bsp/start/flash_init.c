
/* #pragma bss_seg(".finit.data.bss") */
/* #pragma data_seg(".finit.data") */
/* #pragma const_seg(".finit.text.const") */
/* #pragma code_seg(".finit.text") */
/* #pragma str_literal_override(".finit.text.const") */
#include "flash_wp.h"
#include "flash_init.h"
#include "tick_timer_driver.h"
#include "device.h"
#include "vfs.h"
#include "msg.h"
#include "sys_memory.h"
#include "vm.h"
#include "vm_sfc.h"
#include "my_malloc.h"
#include "boot.h"
#include "app_config.h"
#if HAS_NORFS_EN
#include "nor_fs.h"
#endif
#include "tzflash_api.h"
#include "tzflash.h"
#include "tzsfc.h"

#define LOG_TAG_CONST       NORM
#define LOG_TAG             "[finit]"
#include "log.h"


//======================================================================================
/*
extern void exception_irq_handler(void);
void all_init_isr(void)
{
    u32 i;
    unsigned int *israddr = (unsigned int *)IRQ_MEM_ADDR;
    for (i = 0; i < 32; i++) {
        israddr[i] = (u32)exception_irq_handler;
    }
}
*/


//======================================================================================

#ifdef CONFIG_CPU_BD47

struct sydf_cfg_info {
    u32 votp_cfg_addr;
    u32 votp_cfg_len;
    u32 ini_cfg_addr;
    u32 ini_cfg_len;
};

static struct sydf_cfg_info sydf_cfg;
static struct vfs_attr vm_attr;

struct vfs_attr *get_vm_attr_p(void)
{
    return &vm_attr;
}

/*
//static struct vfs_attr eeprom_attr;
struct vfs_attr *get_eeprom_attr_p(void)
{
    return &eeprom_attr;
}
*/

AT_SPI_CODE/*该函数放置段不可更改*/
u32 flash_code_protect_callback(u32 offset, u32 len)
{
    u32 limit_addr = vm_attr.sclust;
    /* log_info("0x%x 0x%x", limit_addr, offset); */
    if ((offset < limit_addr) || ((offset + len) > boot_info.flash_size)) {
        /* 超过正常擦写区域，不进行擦写操作 */
        return 1;
    } else {
        /* 进行擦写操作 */
        return 0;
    }
}


void sdfile_get_votp_cfg_addr_len(u32 *votp_cfg_addr, u32 *votp_cfg_len)
{
    *votp_cfg_addr = sydf_cfg.votp_cfg_addr;
    *votp_cfg_len = sydf_cfg.votp_cfg_len;
    /* y_printf(">>>[test]:votp addr = 0x%x, len = 0x%x\n", sydf_cfg.votp_cfg_addr, sydf_cfg.votp_cfg_len); */
}
void sdfile_get_ini_cfg_info(u32 *ini_cfg_addr, u32 *ini_cfg_len)
{
    *ini_cfg_addr = sydf_cfg.ini_cfg_addr;
    *ini_cfg_len = sydf_cfg.ini_cfg_len;
}

int flash_info_init(void)
{
    u32 err;
    void *pvfs = 0;
    void *pvfile = 0;
    void *device = 0;

    err = vfs_mount(&pvfs, (void *)NULL, (void *) NULL);
    ASSERT(!err, "fii vfs mount : 0x%x\n", err)//TODO for ram optimize
    err = vfs_openbypath(pvfs, &pvfile, "/app_area_head/VM");
    ASSERT(!err, "fii vfs openbypath : 0x%x\n", err)//TODO for ram optimize
    err = vfs_ioctl(pvfile, FS_IOCTL_FILE_ATTR, (int)&vm_attr);
    ASSERT(!err, "fii vfs ioctl : 0x%x\n", err)//TODO for ram optimize
    log_info("file size : 0x%x\nfile sclust : 0x%x\n", vm_attr.fsize, vm_attr.sclust);
    log_info("boot info 0x%x\n", boot_info.flash_size);
    vfs_file_close(&pvfile);
    vfs_fs_close(&pvfs);

    boot_info.vm.vm_saddr = vm_attr.sclust;
    boot_info.vm.vm_size = vm_attr.fsize;

    log_info("boot_info.vm.vm_saddr = 0x%x", boot_info.vm.vm_saddr);
    log_info("boot_info.vm.vm_size  = 0x%x", boot_info.vm.vm_size);
    log_info("boot_info.sfc.app_addr= 0x%x", boot_info.sfc.app_addr);
    log_info("boot_info.sfc.sfc_base_addr= 0x%x", boot_info.sfc.sfc_base_addr);

    log_info("open device sfc");
    device = dev_open(__SFC_NANE, 0);
    ASSERT(((u32)device), "open sfc: 0x%x\n", (u32)device);
    /* u32 capacity = 0; */
    /* dev_ioctl(device, IOCTL_GET_CAPACITY, (u32)&capacity); */
    /* boot_info.flash_size = capacity; */
    /* dev_ioctl(device, IOCTL_SET_VM_INFO, (u32)&boot_info); */
    dev_ioctl(device, IOCTL_SET_PROTECT_INFO, (u32)flash_code_protect_callback);
    dev_close(device);

    /* tzflash_open(NULL, NULL, NULL); */
    u32 unenc_part[2];
    unenc_part[0] = boot_info.vm.vm_saddr;
    unenc_part[1] = FLASH_CPU_ADDR_END - boot_info.sfc.app_addr + boot_info.sfc.sfc_base_addr;
    tzflash_ioctl(NULL, IOCTL_SET_PART_INFO, (u32)unenc_part);

    u32 sydf_get_top_area_info(const char *path, u32 * p_addr, u32 * p_len, u32 times);
    u32 p_addr = 0;
    u32 p_len = 0;
    int ret = sydf_get_top_area_info("otp_cfg", &p_addr, &p_len, 128);
    /* log_info("otp addr:0x%x,len:%d", p_addr, p_len); */
    if (ret == 0) {
        sydf_cfg.votp_cfg_addr = p_addr;
        sydf_cfg.votp_cfg_len = p_len;
    } else {
        sydf_cfg.votp_cfg_addr = 0;
        sydf_cfg.votp_cfg_len = 0;
    }
    /* ret = sydf_get_top_area_info("isd_config.ini", &p_addr, &p_len, 128); */
    /* if (ret == 0) { */
    /*     #<{(| log_info("ini addr:0x%x,len:%d", p_addr, p_len); |)}># */
    /*     sydf_cfg.ini_cfg_addr = p_addr; */
    /*     sydf_cfg.ini_cfg_len = p_len; */
    /* } else { */
    /*     sydf_cfg.ini_cfg_addr = 0; */
    /*     sydf_cfg.ini_cfg_len = 0; */
    /* } */

    return 0;
}

void vm_init_api(void)
{
    u32 err;
    void *pvfs = 0;
    void *pvfile = 0;
    /* void *device = 0; */
    /* u32 capacity = 0; */
    struct vfs_attr eeprom_attr;


    err = vfs_mount(&pvfs, (void *)NULL, (void *)NULL);
    ASSERT(!err, "fii vfs mount : 0x%x\n", err)//TODO for ram optimize
    err = vfs_openbypath(pvfs, &pvfile, "/app_area_head/EEPROM");
    ASSERT(!err, "fii vfs openbypath : 0x%x\n", err)//TODO for ram optimize
    err = vfs_ioctl(pvfile, FS_IOCTL_FILE_ATTR, (int)&eeprom_attr);
    ASSERT(!err, "fii vfs ioctl : 0x%x\n", err)//TODO for ram optimize
    log_info("EEPROM size : 0x%x\nEEPROM sclust : 0x%x\n", eeprom_attr.fsize, eeprom_attr.sclust);
    vfs_file_close(&pvfile);
    vfs_fs_close(&pvfs);

    sysmem_init_api(eeprom_attr.sclust, eeprom_attr.fsize);
    /* extern void nvm_demo(u32 start, u32 size); */
    /* nvm_demo(eeprom_attr.sclust, eeprom_attr.fsize); */
    /*
     *demo
    u8 data_buf[10];
    log_info("memset\n");
    memset(data_buf,0xaa,10);

    log_info("vm write\n");
    sysmem_write_api(SYSMEM_INDEX_DEMO, data_buf, 10);
    memset(data_buf,0x00,10);
    log_info("vm read\n");
    sysmem_read_api(SYSMEM_INDEX_DEMO, data_buf, 10);
    log_info_hexdump(data_buf,10);
    */
}

void flash_system_init(void)
{
    fs_resource_init();
    fs_init();
    flash_info_init();
    tzflash_change_mode();
    vm_init_api();
#if HAS_NORFS_EN
    norfs_init_api();
#endif
}


#else
//BD57
void sdfile_open_read_test()
{
    /* FILE *fp = fopen("mnt/sdfile/res/tone/0.*", "r"); */
    FILE *fp = fopen("mnt/sdfile/res/dir_bin_01", "r");
    if (fp) {
        printf(">>>[test]:--------open OK, len = %d\n", flen(fp));
        struct vfs_attr attr;
        fget_attrs(fp, &attr);
        printf(">>>[test]:-----addr = 0x%x, len = %d\n", attr.sclust, attr.fsize);
        char tmp_buf[32];
        fread(fp, tmp_buf, 32);
        put_buf((u8 *)tmp_buf, 32);
        fclose(fp);
    } else {
        printf(">>>[test]:--------open ERR\n");
    }
}

int flash_info_init(void)
{
    sdfile_init();
    /* sdfile_open_read_test(); */
    return 0;
}

void vm_init_api(void)
{
    //vm_init
    /* syscfg_vm_init(TCFG_VM_INIT_FAST); */
    //void vm_test(void);
    //printf(">>>[test]:===start\n");
    //vm_test();
    //printf(">>>[test]:===end\n");
}

void flash_system_init(void)
{
    flash_info_init();
    tzflash_change_mode();
    vm_init_api();
}

#endif


//======================================================================================


AT_SPI_CODE/*该函数放置段不可更改*/
u32 flash_code_unprotect_callback(u32 offset, u32 len)
{
    return 0;
}

void flash_code_set_unprotect(void)
{
#ifdef CONFIG_CPU_BD47
    void *device = 0;
    //升级前，解开写保护
    device = dev_open(__SFC_NANE, 0);
    dev_ioctl(device, IOCTL_SET_PROTECT_INFO, (u32)flash_code_unprotect_callback);
    tzflash_set_write_protect(0, 0, 0xffffffff);//解保护0~capacity, //写保护耗时较多
#else
    tzflash_set_write_protect(0, 0, 0xffffffff);//解保护0~capacity, //写保护耗时较多
#endif
}

void flash_code_set_protect(void)
{
    //升级后(无论失败成功)，开启写保护
    u32 protect_addr = 0;
#if defined(ROM_SECURE_BOOT)// || defined(USE_TZFLASH_CODE)
    struct vm_info vm = {0};
    //bd57
    extern void sdfile_get_vm_info(struct vm_info * arg);
    sdfile_get_vm_info(&vm);
    protect_addr = vm.vm_saddr;
#else
    //bd47
    void *device = 0;
    device = dev_open(__SFC_NANE, 0);
    dev_ioctl(device, IOCTL_SET_PROTECT_INFO, (u32)flash_code_protect_callback);
    protect_addr = get_vm_attr_p()->sclust;
#endif
    tzflash_set_write_protect(1, 0, protect_addr);//保护0~vm_addr, //写保护耗时较多
}



