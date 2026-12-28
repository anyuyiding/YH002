#ifndef  __EFUSE_H__
#define  __EFUSE_H__

#include "cpu.h"

// bool is_boot_otp();

void efuse_init();
void efuse_dump();
u8 is_fast_boot_mode(void);//0:无快速启动, 1:soff fast_boot,  2:efuse fast_boot

u8 efuse_get_efuse_en_act();
u8 efuse_get_lvd_rst_en();
u8 efuse_get_vddio_lvd_act();
u8 efuse_get_vddio_lvd_lev();
u8 efuse_get_lvd_vbg_lel();
u8 efuse_get_vddio_act();
u8 efuse_get_vddio_lev();
u8 efuse_get_mclr_en();
u8 efuse_get_fast_pu_dis();
u8 efuse_get_pinr_reset_en();
// u8 efuse_get_audio_vbg_trim();//no
u8 efuse_get_vbg_act();
u8 efuse_get_mvbg_lev();
u8 efuse_get_wvbg0_level_trim();
u8 efuse_get_wvbg1_level_trim();
u8 efuse_get_sfc_fast_boot_dis();
// u8 efuse_get_trim_act();

u8 efuse_get_cp_pass();
u8 efuse_get_ft_pass();
u8 efuse_get_need_flash_reset();
u8 efuse_get_flash_io();//0:SPI0_A  1:SPI0_B
u8 efuse_get_current_trim();
u16 efuse_get_vtemp();

u32 efuse_get_chip_id();
u32 get_chip_id();
u32 efuse_get_key_mode();
u32 efuse_get_user_key();
u32 efuse_get_ecc_enable();
u32 efuse_get_ecc_code();

u8 efuse_get_wvdd_level();
u8 efuse_get_ctrim_act();
u8 efuse_get_lco_ldo15_s();
u8 efuse_get_xosc_ldo15_s();
u8 efuse_get_xosc_ldo();
u8 efuse_get_pll_ldo11a_s();
u8 efuse_get_lco_vreg_anas();
u8 efuse_get_lco_vreg_lcs();
u8 efuse_get_lco_caps_6_4();
u8 efuse_get_efuse_version();

u32 efuse_get_efuse_page(u8 page);

u32 get_chip_version();
u32 get_chip_type();

#define      CHIP_VERSION_A     0x00
#define      CHIP_VERSION_B     0x01
#define      CHIP_VERSION_D     0x03

u8 get_cfg_Frequency_offset_tracking();
#endif  /* EFUSE_H */
