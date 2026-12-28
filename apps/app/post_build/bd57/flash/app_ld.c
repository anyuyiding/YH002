// *INDENT-OFF*
/* #include "app_config.h" */
#include  "maskrom_stubs.ld"
#include "irq_vec.h"
#include "board_config.h"
#include "asm/power/power_defined.h"
#include "btcontroller_mode.h"

_BOOT_RAM_SIZE  = 0x24;
_BOOT_RAM_BEGIN = _MASK_EXPORT_MEM_BEGIN - _BOOT_RAM_SIZE;
_NOT_KEEP_RAM_SIZE = 0x3000;

UPDATA_SIZE     = 0x200;
UPDATA_BEG      = _MASK_EXPORT_MEM_BEGIN - UPDATA_SIZE;

#if (CONFIG_BLE_VADV_EN || (CONFIG_BT_MODE==BT_FCC))
CMAC_CODE_INC_SIZE = 1152;
#elif (CONFIG_BLE_CS_EN)
CMAC_CODE_INC_SIZE = 1024 *3;
#elif (CONFIG_BLE_HRATE_FEATURE & CONFIG_BLE_HRATE_8K)
CMAC_CODE_INC_SIZE = 2368;
#else
CMAC_CODE_INC_SIZE = 0;
#endif

CMAC_CODE_SIZE 	= (2*1024 + 128 + 256 + CMAC_CODE_INC_SIZE);
CMAC_RAM0_SIZE 	= (CMAC_CODE_SIZE + 512 + 512);
CMAC_RAM0_BEG 	= _BOOT_RAM_BEGIN - CMAC_RAM0_SIZE ;

RAM0_BEG 		=  _UBOOT_LOADER_RAM_START;
RAM0_SIZE 		= (CMAC_RAM0_BEG - RAM0_BEG);


//config:56k RAM(4k cache)
MEMORY
{
    // app_code: LENGTH = 32M-0x100, 超过32M运行代码需要使用长跳转;
    app_code(rx)        : ORIGIN = _SFC_MEMORY_START_ADDR + 0x100,  LENGTH = 2M-0x100
    irq_vec(rx)         : ORIGIN = _IRQ_MEM_ADDR,                   LENGTH = MAX_IRQ_ENTRY_NUM * 4
    ram0(rw)            : ORIGIN = RAM0_BEG,         				LENGTH = RAM0_SIZE
    boot_ram(rw)        : ORIGIN = _BOOT_RAM_BEGIN,                 LENGTH = _BOOT_RAM_SIZE

	unuse_mem(rw)		: ORIGIN = 0x40000000,						LENGTH = 0x40000000

    cmac_ram0(rwx)      : ORIGIN = CMAC_RAM0_BEG,  					LENGTH = CMAC_RAM0_SIZE

}
ENTRY(_start)

SECTIONS
{

	. = ORIGIN(boot_ram);
	.boot_data ALIGN(4):
	{
		*(.boot_info)
	} > boot_ram


    /* L1 memory sections */
    . = ORIGIN(ram0);
	.debug_data ALIGN(4):
	{
        PROVIDE(debug_buf_start = .);
        *(.debug.data.bss)
        *(.debug.data)
        . = (. + 3) / 4 * 4 ;
    } > ram0

    //AW33的NK_BSS 和 BSS是一致的,没有区别
    .nk_bss (NOLOAD) : SUBALIGN(4)
    {
        nk_ram_start = .;
      *(.not_keep_ram)
      /* *(.rcsp_not_keep_ram) */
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

//#if 0//(TCFG_LOWPOWER_LOWPOWER_SEL == DEEP_SLEEP_EN)
//        . = _NOT_KEEP_RAM_SIZE + ORIGIN(ram0);
//#endif

        PROVIDE(nk_ram_end = .);
    } > ram0


    .data ALIGN(4):
    {
        PROVIDE(data_buf_start = .);
        *(.data_magic)
        *(.data)
        *(.*.data)
        *(.common)

#if (TCFG_LOWPOWER_LOWPOWER_SEL == LOWPOWER_CLOSE)
            *(.power_driver_osc.data.overlay)
#endif
		_bt_lib_data_start = .;
        #include "bt_include/btstack_lib_data.ld"
        #include "bt_controller_include/btctler_lib_data.ld"
		_bt_lib_data_end = .;

//        *(.btram.data.overlay)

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

#if (TCFG_LOWPOWER_RAM_CODE_EN)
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

        ///<--- cmac 代码放ram
		*(.cmac_ram_const)
		*(.cmac_ram_code)
		*(.cmac_sch_ram_code)
		*(.cmac_poff_code)

		*(.cmac_adv_code)
		*(.cmac_conn_code)

		*(.bt_lbuf_code)
		*(.bt_lbuf_const)
		*(.ble_sleep_code)
#endif

    } > ram0

   	OVERLAY : AT(0x200000) SUBALIGN(4)
    {
		.lowpower_overlay
		{
        	PROVIDE(power_driver_data_start = .);
#if TCFG_LOWPOWER_LOWPOWER_SEL
        	PROVIDE(power_driver_osc_data_start = .);
            *(.power_driver_osc.data.overlay)
            *(.power_driver_osc.text.cache.L1.overlay)
            PROVIDE(power_driver_osc_data_end = .);
#endif
            *(.power_driver.data.overlay)
            *(.power_driver.text.cache.L1.overlay)

        . = ALIGN(4);
#if (TCFG_LOWPOWER_LOWPOWER_SEL == DEEP_SLEEP_EN)
		deepsleep_target_begin = .;
        PROVIDE(deepsleep_target_begin = .);
        KEEP(*(.deepsleep_target))
        deepsleep_target_end = .;
        PROVIDE(deepsleep_target_end = .);
#endif
#if (TCFG_LOWPOWER_RAM_CODE_EN)
			*(.power_manage.text.data)
            *(.power_manage.text)
            *(.power_manage.text.const)

    		*(.pdown.text.data)
            *(.pdown.text)
            *(.pdown.text.const)

			*(.lp_flow.text.data)
            *(.lp_flow.text)
            *(.lp_flow.text.const)
#endif
			PROVIDE(power_driver_data_end = .);
		}

		.update_overlay
		{
        	PROVIDE(update_data_start = .);
            *(.update.data.overlay)
        	update_data_overlay_end = .;
            *(.update.data.local_val.overlay) // 大的局部变量共用该段(避免爆栈)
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
            *(.fmna.data.local_val.overlay) // 大的局部变量共用该段
            PROVIDE(fmna_data_overlay_end = .);
        }

		.dut_overlay
		{
#if (CONFIG_BT_MODE == BT_NORMAL)
        	PROVIDE(dut_data_start = .);
			*(.dut.text.cache.L1.overlay)
            PROVIDE(update_data_end = .);
#endif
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

#if (TCFG_LOWPOWER_LOWPOWER_SEL == LOWPOWER_CLOSE)
            *(.power_driver_osc.data.bss.overlay)
#endif
		. = ALIGN(4);
		_bt_lib_bss_start = .;
        #include "bt_include/btstack_lib_bss.ld"
        #include "bt_controller_include/btctler_lib_bss.ld"
		_bt_lib_bss_end = .;

        _system_data_end = .;
    } > ram0

	OVERLAY : AT(0x210000) SUBALIGN(4)
	{
		.lowpower_bss_overlay
		{
		    PROVIDE(power_driver_data_bss_start = .);
#if (TCFG_LOWPOWER_LOWPOWER_SEL)
            *(.power_driver_osc.data.bss.overlay)
#endif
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

    .nv_ram_malloc ALIGN(4)://for bt
    {
        PROVIDE(_nv_ram_malloc_start = .);
        KEEP(*(.sec_bt_nv_ram))
        PROVIDE(_nv_ram_malloc_end = .);
    } > ram0

	p33_sfr_store_addr_val = .;
#ifdef CONFIG_POWER_P33_REG_CHECK
	.p33_sfr_store ALIGN(4):
	{
        KEEP(*(.p33_sfr_store_buf))
	} > ram0
#endif

     .heap_buf ALIGN(4)://for systerm timer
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
        cmac_bss_end  = .;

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
#if (TCFG_LOWPOWER_LOWPOWER_SEL == LOWPOWER_CLOSE)
            *(.power_driver_osc.text.cache.L1.overlay)
#endif
        . = ALIGN(4);
        *(.*.text.btstack.le)
        #include "bt_include/btstack_lib_text.ld"
		. = ALIGN(4);
        *(.*.text.bb.le)
        *(.*.text.ll.le)
        #include "bt_controller_include/btctler_lib_text.ld"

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
        //mouse sensor dev begin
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


#if (!TCFG_LOWPOWER_RAM_CODE_EN)
#if (TCFG_LOWPOWER_LOWPOWER_SEL)
//lowpower need code; no lowpower drop code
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
#endif
        *(.lp_running.*)
        . = ALIGN(4);
        loop_detect_handler_begin = .;
        KEEP(*(.loop_detect_region))
        loop_detect_handler_end = .;

        ///<--- cmac 代码放text
		*(.cmac_ram_const)
		*(.cmac_ram_code)
		*(.cmac_sch_ram_code)
		*(.cmac_poff_code)

		*(.cmac_adv_code)
		*(.cmac_conn_code)

		*(.bt_lbuf_code)
		*(.bt_lbuf_const)
		*(.ble_sleep_code)
#endif

#if (!TCFG_LOWPOWER_RAM_CODE_EN)
#if (TCFG_LOWPOWER_LOWPOWER_SEL)
		*(.power_manage.text.data)
        *(.power_manage.text)
        *(.power_manage.text.const)

    	*(.pdown.text.data)
        *(.pdown.text)
        *(.pdown.text.const)

		*(.lp_flow.text.data)
        *(.lp_flow.text)
        *(.lp_flow.text.const)

#endif
#endif
		pdrv_text_cache_l2_begin = .;
        PROVIDE(pdrv_text_cache_l2_begin = .);

     	*(.power_driver.text.cache.fetch)

		pdrv_text_cache_l2_end = .;
        PROVIDE(pdrv_text_cache_l2_end = .);

#if TCFG_LOWPOWER_SOFF
  		platform_uninitcall_begin = .;
  		KEEP(*(.platform.uninitcall))
  		platform_uninitcall_end = .;
#endif

#if (CONFIG_BT_MODE != BT_NORMAL)
		*(.dut.text.cache.L1.overlay)
#endif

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
        /* . = LENGTH(app_code) - SIZEOF(.data); */
        text_end = .;
	} >app_code


    . = ORIGIN(unuse_mem);
    .unuse_mem ALIGN(32):
	{
#if (TCFG_LOWPOWER_LOWPOWER_SEL == LOWPOWER_CLOSE)
	    *(.lp_target)
	    *(.lp_request)
#endif

#if (TCFG_LOWPOWER_LOWPOWER_SEL != DEEP_SLEEP_EN)
        *(.deepsleep_target)
#endif

#if (TCFG_LOWPOWER_SOFF == 0)
  	*(.platform.uninitcall)
#endif
	} >unuse_mem
}

#include "update/code_v2/update.ld"

//================== Section Info Export ====================//
nk_bss_begin     = ADDR(.nk_bss);
nk_bss_size      = SIZEOF(.nk_bss);

nv_ram_begin     = nk_bss_begin + nk_bss_size;

bss_begin       = ADDR(.bss);
bss_size        = SIZEOF(.bss);

/*除堆栈外的bss区*/
bss_size1       = _system_data_end - _system_data_begin;
bss_begin1      = _system_data_begin;

text_begin      = ADDR(.app_code);
text_size       = SIZEOF(.app_code);
text_end        = text_begin + text_size;

_sdk_text_addr = text_begin;
_sdk_text_size = text_size;
_sdk_text_addr_end = _sdk_text_addr + _sdk_text_size;

data_addr  = ADDR(.data) ;
data_begin = text_end ;
data_size =  SIZEOF(.data) + SIZEOF(.debug_data);

bt_bss         = _bt_lib_bss_end - _bt_lib_bss_start;
bt_data        = _bt_lib_data_end - _bt_lib_data_start;

nk_ram_size      = nk_ram_end - nk_ram_start;
nv_ram_size      = nv_ram_end - nv_ram_begin;
head_buf_size    = _free_end - _free_start;

nk_ram_malloc_size    = _nk_ram_malloc_end -_nk_ram_malloc_start;
nk_ram_remain    = nk_ram_end - _nk_ram_remain_start;

nv_ram_malloc_size    = _nv_ram_malloc_end -_nv_ram_malloc_start;
nv_ram_remain    = nv_ram_end - _nv_ram_remain_start;

//================== power overlay Section Info Export ====================//
lowpower_overlay_addr       = ADDR(.lowpower_overlay);
lowpower_overlay_begin      = data_begin + data_size;
lowpower_overlay_size       = SIZEOF(.lowpower_overlay);
lowpower_overlay_bss_size   = SIZEOF(.lowpower_bss_overlay);

update_overlay_addr       = ADDR(.update_overlay);
update_overlay_begin      = lowpower_overlay_begin + lowpower_overlay_size;
update_overlay_size       = SIZEOF(.update_overlay);

update_overlay_bss_addr   = ADDR(.update_bss_overlay);
update_overlay_bss_size   = SIZEOF(.update_bss_overlay);

fmna_overlay_addr       = ADDR(.fmna_overlay);
fmna_overlay_begin      = update_overlay_begin + update_overlay_size;
fmna_overlay_size       = SIZEOF(.update_overlay);

fmna_overlay_bss_addr   = ADDR(.fmna_bss_overlay);
fmna_overlay_bss_size   = SIZEOF(.fmna_bss_overlay);

dut_overlay_addr       = ADDR(.dut_overlay);
dut_overlay_begin      = fmna_overlay_begin + fmna_overlay_size;
dut_overlay_size       = SIZEOF(.dut_overlay);

dut_overlay_bss_addr   = ADDR(.dut_bss_overlay);
dut_overlay_bss_size   = SIZEOF(.dut_bss_overlay);

//========================================================================//
rcsp_update_sstack_begin = update_data_overlay_end;
rcsp_update_sstack_end = lowpower_overlay_size + lowpower_overlay_addr;








