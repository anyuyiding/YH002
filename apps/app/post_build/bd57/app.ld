

  _SFC_MEMORY_START_ADDR = ABSOLUTE(0x8000000);
  _SFC_MEMORY_END_ADDR = ABSOLUTE(0xfffffff);
  _SFC_MMU_START_ADDR = ABSOLUTE(0x7e00000);
  _SFC_MMU_SIZE = ABSOLUTE(0x200000);
  jlfs_image_head = ABSOLUTE(0x7f0ddac);
  _MASK_ROM_ADDR = ABSOLUTE(0x7ef8000);
  tzflash_cpu2flash_addr = ABSOLUTE(0x7efde34);
  tzflash_flash2cpu_addr = ABSOLUTE(0x7efde38);
  tzflash_write_reg = ABSOLUTE(0x7efde3c);
  tzflash_read_reg = ABSOLUTE(0x7efde40);
  tzflash_update_reg_rom = ABSOLUTE(0x7efde44);
  tzflash_read = ABSOLUTE(0x7efde48);
  tzflash_write_rom = ABSOLUTE(0x7efde4c);
  tzflash_erase_rom = ABSOLUTE(0x7efde50);
  tzspi_enter_spi_mode = ABSOLUTE(0x7ef8f8e);
  tzspi_exit_spi_mode = ABSOLUTE(0x7ef9096);
  tzflash_erase_zone_rom = ABSOLUTE(0x7efde54);
  tzflash_spi_init = ABSOLUTE(0x7efde58);
  tzflash_sfc_init = ABSOLUTE(0x7efde5c);
  tzflash_ioctl_rom = ABSOLUTE(0x7efde60);
  tzflash_sfc_reinit = ABSOLUTE(0x7efde64);
  boot_mmu_init = ABSOLUTE(0x7efde68);
  run_app = ABSOLUTE(0x7efde6c);
  app_version_check = ABSOLUTE(0x7efde70);
  sdk_chip_key_verify_v2 = ABSOLUTE(0x7efde74);
  jl_sm_decrypt_core = ABSOLUTE(0x7efde78);
  crc16_xmodem = ABSOLUTE(0x7efde7c);
  __local_irq_enable = ABSOLUTE(0x7efde80);
  __local_irq_disable = ABSOLUTE(0x7efde84);
  request_irq_rom = ABSOLUTE(0x7efde88);
  lp_signature_set = ABSOLUTE(0x7efde8c);
  memcmp = ABSOLUTE(0x7efde90);
  memcpy = ABSOLUTE(0x7efde94);
  memmove = ABSOLUTE(0x7efde98);
  memset = ABSOLUTE(0x7efde9c);
  strchr = ABSOLUTE(0x7efdea0);
  strcmp = ABSOLUTE(0x7efdea4);
  strcpy = ABSOLUTE(0x7efdea8);
  strncpy = ABSOLUTE(0x7efdeac);
  strlen = ABSOLUTE(0x7efdeb0);
  __muldi3 = ABSOLUTE(0x7efdeb4);
  __udivdi3 = ABSOLUTE(0x7efdeb8);
  __udivmoddi4 = ABSOLUTE(0x7efdebc);
  __umoddi3 = ABSOLUTE(0x7efdec0);
  __ashldi3 = ABSOLUTE(0x7efdec4);
  __fixunssfsi = ABSOLUTE(0x7efdec8);
  __floatsisf = ABSOLUTE(0x7efdecc);
  __floatunsisf = ABSOLUTE(0x7efded0);
  ic_pll_init = ABSOLUTE(0x7efded4);
  sfc_suspend = ABSOLUTE(0x7efded8);
  sfc_resume = ABSOLUTE(0x7efdedc);
  sfc_drop_cache = ABSOLUTE(0x7efdee0);
  get_lrc_nr = ABSOLUTE(0x7efdee4);
  lco48m_init = ABSOLUTE(0x7efdee8);
  IcuEnable = ABSOLUTE(0x7efdeec);
  IcuInitial = ABSOLUTE(0x7efdef0);
  IcuFlushinvAll = ABSOLUTE(0x7efdef4);
  IcuWaitIdle = ABSOLUTE(0x7efdef8);
  IcuSetWayNum = ABSOLUTE(0x7efdefc);
  IcuDisable = ABSOLUTE(0x7efdf00);
  IcuPfetchRegion = ABSOLUTE(0x7efdf04);
  IcuLockRegion = ABSOLUTE(0x7efdf08);
  chip_crc16 = ABSOLUTE(0x7efdf0c);
  CrcDecode = ABSOLUTE(0x7efdf10);
  mask_init = ABSOLUTE(0x7efdf14);
  wdt_clear = ABSOLUTE(0x7efdf18);
  nvram_set_boot_param_with_args = ABSOLUTE(0x7efdf1c);
  chip_reset = ABSOLUTE(0x7efdf20);
  flash_poweron = ABSOLUTE(0x7efdf24);
  flash_poweron_base = ABSOLUTE(0x7efdf28);
  flash_poweroff = ABSOLUTE(0x7efdf2c);
  flash_poweroff_base = ABSOLUTE(0x7efdf30);
  spi_io_mount = ABSOLUTE(0x7efdf34);
  spi_io_unmount = ABSOLUTE(0x7efdf38);
  get_sfc_data_width = ABSOLUTE(0x7efdf3c);
  spi_port_io_init = ABSOLUTE(0x7efdf40);
  spi_port_io_uninit = ABSOLUTE(0x7efdf44);
  get_cur_flash_port = ABSOLUTE(0x7efdf48);
  usb_slave_mode = ABSOLUTE(0x7efdf4c);
  uart_set_dma_dir = ABSOLUTE(0x7efdf50);
  doe = ABSOLUTE(0x7efdf54);
  cbuf_read = ABSOLUTE(0x7efdf58);
  cbuf_prewrite = ABSOLUTE(0x7efdf5c);
  cbuf_updata_prewrite = ABSOLUTE(0x7efdf60);
  cbuf_discard_prewrite = ABSOLUTE(0x7efdf64);
  cbuf_write = ABSOLUTE(0x7efdf68);
  cbuf_is_write_able = ABSOLUTE(0x7efdf6c);
  cbuf_write_alloc = ABSOLUTE(0x7efdf70);
  cbuf_write_updata = ABSOLUTE(0x7efdf74);
  cbuf_read_alloc = ABSOLUTE(0x7efdf78);
  cbuf_read_updata = ABSOLUTE(0x7efdf7c);
  cbuf_init = ABSOLUTE(0x7efdf80);
  cbuf_clear = ABSOLUTE(0x7efdf84);
  cbuf_rewrite = ABSOLUTE(0x7efdf88);
  cbuf_get_writeptr = ABSOLUTE(0x7efdf8c);
  cbuf_get_data_size = ABSOLUTE(0x7efdf90);
  cbuf_get_readptr = ABSOLUTE(0x7efdf94);
  cbuf_read_goback = ABSOLUTE(0x7efdf98);
  cbuf_get_data_len = ABSOLUTE(0x7efdf9c);
  cbuf_read_alloc_len = ABSOLUTE(0x7efdfa0);
  cbuf_read_alloc_len_updata = ABSOLUTE(0x7efdfa4);
  clock_enter_deep_sleep = ABSOLUTE(0x7efdfa8);
  clock_exit_deep_sleep = ABSOLUTE(0x7efdfac);
  mpu_enter_deep_sleep = ABSOLUTE(0x7efdfb0);
  mpu_exit_deepsleep = ABSOLUTE(0x7efdfb4);
  sfc_enter_deepsleep = ABSOLUTE(0x7efdfb8);
  sfc_exit_deepsleep = ABSOLUTE(0x7efdfbc);
  irq_enter_deepsleep = ABSOLUTE(0x7efdfc0);
  irq_exit_deepsleep = ABSOLUTE(0x7efdfc4);
  core_sfr_enter_deepsleep = ABSOLUTE(0x7efdfc8);
  core_sfr_exit_deepsleep = ABSOLUTE(0x7efdfcc);
  rom_gpio_enter_deep_sleep = ABSOLUTE(0x7efdfd0);
  rom_gpio_exit_deep_sleep = ABSOLUTE(0x7efdfd4);
  app_gpio_enter_deep_sleep = ABSOLUTE(0x7efdfd8);
  app_gpio_exit_deepsleep = ABSOLUTE(0x7efdfdc);
  crossbar_enter_deep_sleep = ABSOLUTE(0x7efdfe0);
  crossbar_exit_deep_sleep = ABSOLUTE(0x7efdfe4);
  iomc_enter_deep_sleep = ABSOLUTE(0x7efdfe8);
  iomc_exit_deep_sleep = ABSOLUTE(0x7efdfec);
  xosc_async_init = ABSOLUTE(0x7efdff0);
  tcnt_us = ABSOLUTE(0x7efdff4);
  tus_cnt = ABSOLUTE(0x7efdff8);
  lptmr_get_cnt = ABSOLUTE(0x7efdffc);
  _IRQ_MEM_ADDR = ABSOLUTE(0x7f0df00);
  _RAM_LIMIT_L = ABSOLUTE(0x7f01000);
  _RAM_LIMIT_H = ABSOLUTE(0x7f0e000);
  _MASK_USED_MEM_END = ABSOLUTE(0x7f0d93c);
  _MASK_EXPORT_MEM_BEGIN = ABSOLUTE(0x7f0dd30);
  _MASK_EXPORT_MEM_SIZE = ABSOLUTE(0x104);
  _UBOOT_LOADER_RAM_START = ABSOLUTE(0x7f01000);
  _UBOOT_LOADER_RAM_END = ABSOLUTE(0x7f0d130);
  _UBOOT_LOADER_RAM_SIZE = ABSOLUTE(0xc130);
  efuse_rd_page = ABSOLUTE(0x7efa87e);
  g_boot_soft_flag = ABSOLUTE(0x7f0dd30);
  irq_lock_cnt = ABSOLUTE(0x7f0ddf8);
  efuse_page0 = ABSOLUTE(0x7f0dde8);
  efuse_page1 = ABSOLUTE(0x7f0ddec);
  efuse_page2 = ABSOLUTE(0x7f0ddf0);
  efuse_page3 = ABSOLUTE(0x7f0ddf4);
  flash_context = ABSOLUTE(0x7f0de18);
  nvram_list = ABSOLUTE(0x7f0dd44);
  exception_irq_handler = ABSOLUTE(0x7ef8004);






















_BOOT_RAM_SIZE = 0x24;
_BOOT_RAM_BEGIN = _MASK_EXPORT_MEM_BEGIN - _BOOT_RAM_SIZE;
_NOT_KEEP_RAM_SIZE = 0x3000;

UPDATA_SIZE = 0x200;
UPDATA_BEG = _MASK_EXPORT_MEM_BEGIN - UPDATA_SIZE;
CMAC_CODE_INC_SIZE = 0;


CMAC_CODE_SIZE = (2*1024 + 128 + 256 + CMAC_CODE_INC_SIZE);
CMAC_RAM0_SIZE = (CMAC_CODE_SIZE + 512 + 512);
CMAC_RAM0_BEG = _BOOT_RAM_BEGIN - CMAC_RAM0_SIZE ;

RAM0_BEG = _UBOOT_LOADER_RAM_START;
RAM0_SIZE = (CMAC_RAM0_BEG - RAM0_BEG);



MEMORY
{

    app_code(rx) : ORIGIN = _SFC_MEMORY_START_ADDR + 0x100, LENGTH = 2M-0x100
    irq_vec(rx) : ORIGIN = _IRQ_MEM_ADDR, LENGTH = 64 * 4
    ram0(rw) : ORIGIN = RAM0_BEG, LENGTH = RAM0_SIZE
    boot_ram(rw) : ORIGIN = _BOOT_RAM_BEGIN, LENGTH = _BOOT_RAM_SIZE

 unuse_mem(rw) : ORIGIN = 0x40000000, LENGTH = 0x40000000

    cmac_ram0(rwx) : ORIGIN = CMAC_RAM0_BEG, LENGTH = CMAC_RAM0_SIZE

}
ENTRY(_start)

SECTIONS
{

 . = ORIGIN(boot_ram);
 .boot_data ALIGN(4):
 {
  *(.boot_info)
 } > boot_ram



    . = ORIGIN(ram0);
 .debug_data ALIGN(4):
 {
        PROVIDE(debug_buf_start = .);
        *(.debug.data.bss)
        *(.debug.data)
        . = (. + 3) / 4 * 4 ;
    } > ram0


    .nk_bss (NOLOAD) : SUBALIGN(4)
    {
        nk_ram_start = .;
      *(.not_keep_ram)

      *(.update_ctrl_ram)
      *(.update_main_not_keep_ram)
      *(.testbox_uart_not_keep_ram)
        PROVIDE(_nk_ram_malloc_start = .);
        KEEP(*(.sec_bt_nk_ram))
        PROVIDE(_nk_ram_malloc_end = .);

        . = ALIGN(4);
  *(.sstack_magic);
        . = ALIGN(4);
        _cpu0_sstack_begin = .;
        PROVIDE(cpu0_sstack_begin = .);
        KEEP(*(.sstack))
        . = ALIGN(4);
        _cpu0_sstack_end = .;
        PROVIDE(cpu0_sstack_end = .);
        KEEP(*(.sstack_top))
        . = ALIGN(4);
  *(.sstack_magic0);
        . = ALIGN(4);

        PROVIDE(_nk_ram_remain_start = .);





        PROVIDE(nk_ram_end = .);
    } > ram0


    .data ALIGN(4):
    {
        PROVIDE(data_buf_start = .);
        *(.data_magic)
        *(.data)
        *(.*.data)
        *(.common)




  _bt_lib_data_start = .;


        btstack_data_start = .;
        *(.bt_stack_data)
        *(.ble_db_data)
        *(.ble_sm_data)
        *(.ble_att_data)
        *(.ble_gatt_data)
        *(.app_ble_manage.data)
        *(.app_spp_manage.data)


        BTSTACK_LE_HOST_MESH_DATA_START = .;
  . = (. +3) & ~ 3;
        _net_buf_pool_list = .;
        *(._net_buf_pool.static.*)

        *(.ble_mesh_data)
        *(.ble_mesh_tinycrypt_data)
        BTSTACK_LE_HOST_MESH_DATA_SIZE = ABSOLUTE(. - BTSTACK_LE_HOST_MESH_DATA_START);


        _fmna_data_begin = .;
        *(.fmna_stack_data)
        *(.fmna_plaform_data)
        *(.fmna_crypto_data)
        _fmna_data_end = .;
        btstack_fmna_data_size = ABSOLUTE(. - _fmna_data_begin);

        . = ALIGN(4);
        _gfps_data_begin = .;
        *(.google_fast_pair.data)
        _gfps_data_end = .;

        . = ALIGN(4);
        *(.crypto_data)
        *(.uECC_data)

        . = ALIGN(4);

        btstack_data_end = .;
        btctler_data_start = .;

        BTCTLER_CONTROLLER_DATA_START = .;
        *(.bt_rf_data)
  *(.vendor_manager_data)
  *(.hci_controller_data)
        BTCTLER_CONTROLLER_DATA_SIZE = ABSOLUTE(. - BTCTLER_CONTROLLER_DATA_START);

        BTCTLER_LE_CONTROLLER_DATA_START = .;
        *(.ble_ll_data)
        *(.ble_rf_data)
        *(.ble_hci_data)

        BTCTLER_LE_CONTROLLER_DATA_SIZE = ABSOLUTE(. - BTCTLER_LE_CONTROLLER_DATA_START);

        BTCTLER_CL_DATA_START = .;
        BTCTLER_CL_DATA_SIZE = ABSOLUTE(. - BTCTLER_CL_DATA_START);

        btctler_data_end = .;
 _bt_lib_data_end = .;



  cache_Lx_code_text_begin = .;

  *(.cmac_sch_data)
  *(.cmac_lib_data)
  *(.cmac_app_data)
  *(.bt_lbuf_data)

  *libcompiler_rt.a*:(.text .rodata)

  *(.audio_isr_text)
        *(.*.text.cache.L1)
        *(.*.text.cache.L2)
        *(.*.text.cache.L3)
        *(.log_ut_text)

        . = ALIGN(4);


        lp_target_begin = .;
        PROVIDE(lp_target_begin = .);
        KEEP(*(.lp_target))
            lp_target_end = .;
        PROVIDE(lp_target_end = .);

        . = ALIGN(4);
        lp_request_begin = .;
        PROVIDE(lp_request_begin = .);
        KEEP(*(.lp_request))
            lp_request_end = .;
        PROVIDE(lp_request_end = .);

        *(.lp_running.*)
            . = ALIGN(4);
        loop_detect_handler_begin = .;
        KEEP(*(.loop_detect_region))
        loop_detect_handler_end = .;


  *(.cmac_ram_const)
  *(.cmac_ram_code)
  *(.cmac_sch_ram_code)
  *(.cmac_poff_code)

  *(.cmac_adv_code)
  *(.cmac_conn_code)

  *(.bt_lbuf_code)
  *(.bt_lbuf_const)
  *(.ble_sleep_code)


    } > ram0

    OVERLAY : AT(0x200000) SUBALIGN(4)
    {
  .lowpower_overlay
  {
         PROVIDE(power_driver_data_start = .);

         PROVIDE(power_driver_osc_data_start = .);
            *(.power_driver_osc.data.overlay)
            *(.power_driver_osc.text.cache.L1.overlay)
            PROVIDE(power_driver_osc_data_end = .);

            *(.power_driver.data.overlay)
            *(.power_driver.text.cache.L1.overlay)

        . = ALIGN(4);

  deepsleep_target_begin = .;
        PROVIDE(deepsleep_target_begin = .);
        KEEP(*(.deepsleep_target))
        deepsleep_target_end = .;
        PROVIDE(deepsleep_target_end = .);


   *(.power_manage.text.data)
            *(.power_manage.text)
            *(.power_manage.text.const)

      *(.pdown.text.data)
            *(.pdown.text)
            *(.pdown.text.const)

   *(.lp_flow.text.data)
            *(.lp_flow.text)
            *(.lp_flow.text.const)

   PROVIDE(power_driver_data_end = .);
  }

  .update_overlay
  {
         PROVIDE(update_data_start = .);
            *(.update.data.overlay)
         update_data_overlay_end = .;
            *(.update.data.local_val.overlay)
            PROVIDE(update_data_end = .);
  }

        .fmna_overlay
        {
            PROVIDE(fmna_data_overlay_start = .);
            *(.fmna.data.overlay)
            fmna_data_overlay_end = .;
            *(.fmna.bss.pairring1.overlay)
            *(.fmna.bss.pairring2.overlay)
            *(.fmna.bss.pairring3.overlay)
            *(.fmna.data.local_val.overlay)
            PROVIDE(fmna_data_overlay_end = .);
        }

  .dut_overlay
  {

         PROVIDE(dut_data_start = .);
   *(.dut.text.cache.L1.overlay)
            PROVIDE(update_data_end = .);

  }

  .hw_bt_overlay
  {
         PROVIDE(hw_bt_bss_overlay_start = .);
   *(.hw_bt.bss.overlay1)
   *(.hw_bt.bss.overlay2)
            PROVIDE(hw_bt_bss_overlay__end = .);
  }


    } > ram0

 cache_Lx_code_text_end = .;

    .bss cache_Lx_code_text_end (NOLOAD) : SUBALIGN(4)
    {
        PROVIDE(bss_buf_start = .);
        . = ALIGN(4);
  *(.stack_magic);
        . = ALIGN(4);
        _cpu0_ustack_begin = .;
        PROVIDE(cpu0_ustack_begin = .);
        KEEP(*(.ustack))
        . = ALIGN(4);
        _cpu0_ustack_end = .;
        PROVIDE(cpu0_ustack_end = .);
        KEEP(*(.ustack_top))
        . = ALIGN(4);
  *(.stack_magic0);
  . = ALIGN(4);
  _system_data_begin = .;
        *(.bss)
        *(.*.data.bss)
        *(.non_volatile_ram)

  *(.cmac_sch_bss)
  *(.cmac_lib_bss)
  *(.cmac_app_bss)
  *(.bt_lbuf_bss)
  *(.ble_rf_bss)
        *(.usb_config_var)
        *(.hid_config_var)
        *(.usb_hid.keep_ram)




  . = ALIGN(4);
  _bt_lib_bss_start = .;


        btstack_bss_start = .;
        *(.bt_stack_bss)
        *(.ble_db_bss)
        *(.ble_sm_bss)
        *(.ble_att_bss)
        *(.ble_gatt_bss)
        *(.btstack_pool)
        *(.app_ble_manage.data.bss)
        *(.app_spp_manage.data.bss)


        BTSTACK_LE_HOST_MESH_BSS_START = .;
        *(.ble_mesh_bss)
        *(.ble_mesh_tinycrypt_bss)
        BTSTACK_LE_HOST_MESH_BSS_SIZE = ABSOLUTE(. - BTSTACK_LE_HOST_MESH_BSS_START);


        . = ALIGN(4);
        _fmna_bss_begin = .;
        *(.fmna_stack_bss)
        *(.fmna_plaform_bss)
        *(.fmna_crypto_bss)
        _fmna_bss_end = .;
        btstack_fmna_bss_size = _fmna_bss_end - _fmna_bss_begin;

        . = ALIGN(4);
        _gfps_bss_begin = .;
        *(.google_fast_pair.data.bss)
        _gfps_bss_end = .;

        . = ALIGN(4);
        *(.crypto_bss)
        *(.uECC_bss)

        . = ALIGN(4);

        btstack_bss_end = .;
        btctler_bss_start = .;

        BTCTLER_CONTROLLER_BSS_START = .;


        *(.bt_rf_data_bss)
  *(.hci_controller_data_bss)
  *(.vendor_manager_data_bss)
        BTCTLER_CONTROLLER_BSS_SIZE = ABSOLUTE(. - BTCTLER_CONTROLLER_BSS_START);

        BTCTLER_LE_CONTROLLER_BSS_START = .;
        *(.ble_hci_data_bss)
        *(.ble_ll_data_bss)
        *(.ble_rf_data_bss)
        BTCTLER_LE_CONTROLLER_BSS_SIZE = ABSOLUTE(. - BTCTLER_LE_CONTROLLER_BSS_START);

        BTCTLER_CL_BSS_START = .;
        BTCTLER_CL_BSS_SIZE = ABSOLUTE(. - BTCTLER_CL_BSS_START);

        btctler_bss_end = .;
 _bt_lib_bss_end = .;

        _system_data_end = .;
    } > ram0

 OVERLAY : AT(0x210000) SUBALIGN(4)
 {
  .lowpower_bss_overlay
  {
      PROVIDE(power_driver_data_bss_start = .);

            *(.power_driver_osc.data.bss.overlay)

            *(.power_driver.data.bss.overlay)
            PROVIDE(power_driver_data_bss_end = .);
  }

  .update_bss_overlay
  {
         PROVIDE(update_bss_start = .);
            *(.update.bss.overlay)
            PROVIDE(update_bss_end = .);
  }

        .fmna_bss_overlay
        {
            PROVIDE(fmna_bss_overlay_start = .);
            *(.fmna.bss.pairring4.overlay)
            PROVIDE(fmna_bss_overlay_end = .);
        }

        .dut_bss_overlay
        {
            PROVIDE(dut_bss_overlay_start = .);
            *(.dut.bss.overlay)
            PROVIDE(dut_bss_overlay_end = .);
        }

 } > ram0

    .nv_ram_malloc ALIGN(4):
    {
        PROVIDE(_nv_ram_malloc_start = .);
        KEEP(*(.sec_bt_nv_ram))
        PROVIDE(_nv_ram_malloc_end = .);
    } > ram0

 p33_sfr_store_addr_val = .;







     .heap_buf ALIGN(4):
    {
        PROVIDE(_free_start = .);
        KEEP(*(.sec_sys_heap))
        PROVIDE(_nv_ram_remain_start = .);
        . = LENGTH(ram0) + ORIGIN(ram0);
        PROVIDE(_free_end = .);
    } > ram0

     PROVIDE(nv_ram_end = .);
     _ram_end = .;

 . = ORIGIN(cmac_ram0);
 .cmac ALIGN(32):
 {
  cmac_bin_begin = .;
     *(.version)
  . = cmac_bin_begin + 48;

        cmac_code_begin = .;
     *(.cmac_code)
  . = cmac_bin_begin + CMAC_CODE_SIZE;
        cmac_code_end = . ;

        cmac_bss_begin = .;
     *(.cmac_bss)
        cmac_bss_end = .;

  . = ALIGN(4);

 } >cmac_ram0


    . = ORIGIN(app_code);
    .app_code ALIGN(32):
    {

        app_code_text_begin = .;
        KEEP(*(.chip_entry_text))
        *(.start.text)
        *(.*.text.const)
        *(.*.text)
        *(.version)
        *(.debug)
        *(.debug.text.const)
        *(.debug.text)
        *(.debug.string)
        *(.text)



        . = ALIGN(4);
        *(.*.text.btstack.le)



        btstack_code_start = .;

        . = ALIGN(4);

        a2dp_source_media_codec_begin = .;
        KEEP(*(.a2dp_source_media_codec))
            a2dp_source_media_codec_end = .;
        a2dp_sink_media_probe_begin = .;
        KEEP(*(.a2dp_sink_media_probe))
            a2dp_sink_media_probe_end = .;

        a2dp_sink_media_codec_begin = .;
        KEEP(*(.a2dp_sink_media_codec))
            a2dp_sink_media_codec_end = .;

        a2dp_event_handler_begin = .;
        KEEP(*(.a2dp_event_handler))
            a2dp_event_handler_end = .;

        sdp_record_item_begin = .;
        KEEP(*(.sdp_record_item))
            sdp_record_item_end = .;

        bt_sleep_begin = .;
        KEEP(*(.bt_sleep))
            bt_sleep_end = .;

        BTSTACK_LE_CODE_START = .;
  *(.bt_stack_const)
  *(.bt_stack_code)
        *(.app_ble_manage.text)
        *(.app_ble_manage.text.const)
        *(.app_spp_manage.text)
        *(.app_spp_manage.text.const)
        BTSTACK_LE_CODE_SIZE = ABSOLUTE(. - BTSTACK_LE_CODE_START);

        BTSTACK_LE_DB_CODE_START = .;
        *(.ble_db_const)
        *(.ble_db_code)
        BTSTACK_LE_DB_CODE_SIZE = ABSOLUTE(. - BTSTACK_LE_DB_CODE_START);

        BTSTACK_LE_ATT_CODE_START = .;
        *(.ble_att_const)
        *(.ble_att_code)
        *(.ble_gatt_const)
        *(.ble_gatt_code)
        BTSTACK_LE_ATT_CODE_SIZE = ABSOLUTE(. - BTSTACK_LE_ATT_CODE_START);

        BTSTACK_LE_SM_CODE_START = .;
        *(.ble_sm_const)
        *(.ble_sm_code)
        BTSTACK_LE_SM_CODE_SIZE = ABSOLUTE(. - BTSTACK_LE_SM_CODE_START);


        BTSTACK_LE_HOST_MESH_CODE_START = .;
        *(.ble_mesh_code)
        *(.ble_mesh_tinycrypt_code)

        *(.ble_mesh_const)
        *(.ble_mesh_tinycrypt_const)
        BTSTACK_LE_HOST_MESH_CODE_SIZE = ABSOLUTE(. - BTSTACK_LE_HOST_MESH_CODE_START);


        _fmna_const_begin = .;
        *(.fmna_stack_const)
        *(.fmna_plaform_const)
        *(.fmna_crypto_const)
        _fmna_const_end = .;
        . = ALIGN(4);
        _fmna_code_begin = .;
        *(.fmna_stack_code)
        *(.fmna_plaform_code)
        *(.fmna_crypto_code)
        _fmna_code_end = .;
        btstack_fmna_const_size = _fmna_const_end - _fmna_const_begin;
        btstack_fmna_code_size = _fmna_code_end - _fmna_code_begin;

        . = ALIGN(4);
        _gfps_text_begin = .;
        *(.google_fast_pair.text)
        *(.google_fast_pair.text.const)
        _gfps_text_end = .;

        . = ALIGN(4);
        *(.crypto_code)
        *(.uECC_code)
        *(.uECC_const)
        *(.crypto_const)
        . = ALIGN(4);

        btstack_code_end = .;
  . = ALIGN(4);


        BTSTACK_CODE_TOTAL_SIZE = btstack_code_end - btstack_code_start;
 . = ALIGN(4);
        *(.*.text.bb.le)
        *(.*.text.ll.le)

        btctler_code_start = .;
        . = ALIGN(4);

        BTCTLER_CONTROLLER_CODE_START = .;
  KEEP(*(.bt_rf_text_const))
  KEEP(*(.bt_rf_text))
        BTCTLER_CONTROLLER_CODE_SIZE = ABSOLUTE(. - BTCTLER_CONTROLLER_CODE_START);

        BTCTLER_CONTROLLER_HCI_CODE_START = .;
  *(.vendor_manager_text_const)
  *(.vendor_manager_text)
  *(.hci_controller_text_const)
  *(.hci_controller_text)
        BTCTLER_CONTROLLER_HCI_CODE_SIZE = ABSOLUTE(. - BTCTLER_CONTROLLER_HCI_CODE_START);

        BTCTLER_LE_CONTROLLER_BLE_RF_CODE_START = .;
  *(.ble_rf_text_const)
  *(.ble_rf_text)
        BTCTLER_LE_CONTROLLER_BLE_RF_CODE_SIZE = ABSOLUTE(. - BTCTLER_LE_CONTROLLER_BLE_RF_CODE_START);

        BTCTLER_LE_CONTROLLER_BLE_LL_CODE_START = .;
     *(.ble_ll_text_const)
     *(.ble_ll_text)
        BTCTLER_LE_CONTROLLER_BLE_LL_CODE_SIZE = ABSOLUTE(. - BTCTLER_LE_CONTROLLER_BLE_LL_CODE_START);

        BTCTLER_LE_CONTROLLER_BLE_HCI_CODE_START = .;
  *(.ble_hci_text_const)
  *(.ble_hci_text)

        btctler_code_end = .;
        BTCTLER_LE_CONTROLLER_BLE_HCI_CODE_SIZE = ABSOLUTE(. - BTCTLER_LE_CONTROLLER_BLE_HCI_CODE_START);
        BTCTLER_LE_CONTROLLER_CODE_SIZE = BTCTLER_LE_CONTROLLER_BLE_RF_CODE_SIZE + BTCTLER_LE_CONTROLLER_BLE_LL_CODE_SIZE + BTCTLER_LE_CONTROLLER_BLE_HCI_CODE_SIZE;

        BTCTLER_CL_CODE_START = .;
        BTCTLER_CL_CODE_SIZE = ABSOLUTE(. - BTCTLER_CL_CODE_START);
        BTCTLER_CODE_TOTAL = (btctler_code_end - btctler_code_start);

        _SPI_CODE_START = .;
        *(.spi_code)
        . = ALIGN(4);
        _SPI_CODE_END = .;

        *(.hsafe.code*)
        . = ALIGN(4);

        . = ALIGN(4);
        _SFC_TRIM_CODE_START = . ;
        *(.sfc_trim_code)
        . = ALIGN(4);
        _SFC_TRIM_CODE_END = . ;

        *(.rodata*)
        *(.ins)
        app_code_text_end = . ;

        . = ALIGN(4);
        vfs_ops_begin = .;
        KEEP(*(.vfs_operations))
        vfs_ops_end = .;

        . = ALIGN(4);
  _syscfg_ops_begin = .;
  PROVIDE(syscfg_ops_begin = .);
  KEEP(*(.syscfg.2.ops))
  KEEP(*(.syscfg.1.ops))
  KEEP(*(.syscfg.0.ops))
  _syscfg_ops_end = .;
  PROVIDE(syscfg_ops_end = .);


        . = ALIGN(4);
        app_main_begin = .;
        KEEP(*(.app_main))
        app_main_end = .;

        gsensor_dev_begin = .;
        KEEP(*(.gsensor_dev))
        gsensor_dev_end = .;

        . = ALIGN(4);

        OMSensor_dev_begin = .;
        KEEP(*(.omsensor_dev))
        OMSensor_dev_end = .;

        . = ALIGN(4);
        PROVIDE(device_node_begin = .);
        KEEP(*(.device))
        PROVIDE(device_node_end = .);

        . = ALIGN(4);
        hsb_critical_handler_begin = .;
        KEEP(*(.hsb_critical_txt))
        hsb_critical_handler_end = .;

        . = ALIGN(4);
        lsb_critical_handler_begin = .;
        KEEP(*(.lsb_critical_txt))
        lsb_critical_handler_end = .;
  pdrv_text_cache_l2_begin = .;
        PROVIDE(pdrv_text_cache_l2_begin = .);

      *(.power_driver.text.cache.fetch)

  pdrv_text_cache_l2_end = .;
        PROVIDE(pdrv_text_cache_l2_end = .);


    platform_uninitcall_begin = .;
    KEEP(*(.platform.uninitcall))
    platform_uninitcall_end = .;






  *(.cmac_lib_code)
  *(.cmac_lib_const)
  *(.cmac_app_code)
  *(.cmac_app_const)
  *(.cmac_scan_code)
  *(.cmac_escan_code)
  *(.cmac_eadv_code)


    cmac_sch_begin = .;
  *(.cmac_sch_code)
  *(.cmac_sch_const)
    cmac_sch_end = .;
  cmac_sch_size = cmac_sch_end - cmac_sch_begin;


  *(.ble_ll_code)
  *(.ble_rf_code)

        . = ALIGN(32);

        text_end = .;
 } >app_code


    . = ORIGIN(unuse_mem);
    .unuse_mem ALIGN(32):
 {
 } >unuse_mem
}




SECTIONS
{
    .data : ALIGN(4)
    {
        update_data_start = .;

        update_data_end = .;
    } > ram0

    .bss (NOLOAD) :ALIGN(4)
    {
        update_bss_start = .;

        *(.update_bss)
        update_bss_end = .;
    } > ram0


    .app_code : ALIGN(4)
    {
  update_code_start = .;

  *(.bt_updata_ram_code)
  *(.update_const)
  *(.update_code)

  update_code_end = .;

  . = ALIGN(4);

 } >app_code


    UPDATE_CODE_TOTAL_SIZE = update_code_end - update_code_start;
}


nk_bss_begin = ADDR(.nk_bss);
nk_bss_size = SIZEOF(.nk_bss);

nv_ram_begin = nk_bss_begin + nk_bss_size;

bss_begin = ADDR(.bss);
bss_size = SIZEOF(.bss);


bss_size1 = _system_data_end - _system_data_begin;
bss_begin1 = _system_data_begin;

text_begin = ADDR(.app_code);
text_size = SIZEOF(.app_code);
text_end = text_begin + text_size;

_sdk_text_addr = text_begin;
_sdk_text_size = text_size;
_sdk_text_addr_end = _sdk_text_addr + _sdk_text_size;

data_addr = ADDR(.data) ;
data_begin = text_end ;
data_size = SIZEOF(.data) + SIZEOF(.debug_data);

bt_bss = _bt_lib_bss_end - _bt_lib_bss_start;
bt_data = _bt_lib_data_end - _bt_lib_data_start;

nk_ram_size = nk_ram_end - nk_ram_start;
nv_ram_size = nv_ram_end - nv_ram_begin;
head_buf_size = _free_end - _free_start;

nk_ram_malloc_size = _nk_ram_malloc_end -_nk_ram_malloc_start;
nk_ram_remain = nk_ram_end - _nk_ram_remain_start;

nv_ram_malloc_size = _nv_ram_malloc_end -_nv_ram_malloc_start;
nv_ram_remain = nv_ram_end - _nv_ram_remain_start;


lowpower_overlay_addr = ADDR(.lowpower_overlay);
lowpower_overlay_begin = data_begin + data_size;
lowpower_overlay_size = SIZEOF(.lowpower_overlay);
lowpower_overlay_bss_size = SIZEOF(.lowpower_bss_overlay);

update_overlay_addr = ADDR(.update_overlay);
update_overlay_begin = lowpower_overlay_begin + lowpower_overlay_size;
update_overlay_size = SIZEOF(.update_overlay);

update_overlay_bss_addr = ADDR(.update_bss_overlay);
update_overlay_bss_size = SIZEOF(.update_bss_overlay);

fmna_overlay_addr = ADDR(.fmna_overlay);
fmna_overlay_begin = update_overlay_begin + update_overlay_size;
fmna_overlay_size = SIZEOF(.update_overlay);

fmna_overlay_bss_addr = ADDR(.fmna_bss_overlay);
fmna_overlay_bss_size = SIZEOF(.fmna_bss_overlay);

dut_overlay_addr = ADDR(.dut_overlay);
dut_overlay_begin = fmna_overlay_begin + fmna_overlay_size;
dut_overlay_size = SIZEOF(.dut_overlay);

dut_overlay_bss_addr = ADDR(.dut_bss_overlay);
dut_overlay_bss_size = SIZEOF(.dut_bss_overlay);


rcsp_update_sstack_begin = update_data_overlay_end;
rcsp_update_sstack_end = lowpower_overlay_size + lowpower_overlay_addr;
