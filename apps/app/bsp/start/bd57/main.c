/*********************************************************************************************
    *   Filename        : main.c

    *   Description     :

    *   Author          :

    *   Email           :

    *   Last modifiled  :

    *   Copyright:(c)JIELI  2011-2017  @ , All Rights Reserved.
*********************************************************************************************/
#pragma bss_seg(".main.data.bss")
#pragma data_seg(".main.data")
#pragma const_seg(".main.text.const")
#pragma code_seg(".main.text")
#pragma str_literal_override(".main.text.const")

#include "cpu_debug.h"
#include "app_main.h"
#include "config.h"
#include "app_config.h"
#include "common.h"
#include "gpio.h"
#include "clock.h"
#include "clock_hw.h"
#include "maskrom.h"
#include "init.h"
#include "asm/power_interface.h"
#include "efuse.h"
#include "app_modules.h"
#include "my_malloc.h"
#include "sys_timer.h"
#include "flash_init.h"
#include "tick_timer_driver.h"
#include "cpu_debug.h"
#include "gpadc.h"
#include "rtc/rtc_dev.h"

#define LOG_TAG_CONST       MAIN
#define LOG_TAG             "[main]"
#include "log.h"


//extern void emu_init();
extern void stack_inquire(void);
extern void system_init(void);
extern void board_init();
extern void board_adc_init();

#if TESTBOX_UART_UPDATE_EN
extern u8 g_testbox_uart_up_flag;
#endif

extern u8 osc_1pin_sta;

void boot_osc_1pin_init();

#define VERSION_HALF_BYTE(a,b)  ((a>>b)&0x0f)
static void sdk_verison_info(void)
{
    log_info("sdk version: AW33N_sdk_release_v%01x.%01x.%01x, sub=%03x, export_date:%d", \
             VERSION_HALF_BYTE(SDK_VERSION_CFG_DEFINE, 20), VERSION_HALF_BYTE(SDK_VERSION_CFG_DEFINE, 16), VERSION_HALF_BYTE(SDK_VERSION_CFG_DEFINE, 12), \
             (SDK_VERSION_CFG_DEFINE & 0xfff), SDK_VERSION_DATE_DEFINE);
}

void io_toggle()
{
    JL_PORTA->DIR &= ~BIT(1);
    while (0) {
        JL_PORTA->OUT ^=  BIT(1);
    }
}

void strc32k_test_init()
{
    P3_STRC32K_CON0 = 0xf;
    P3_STRC32K_CON0 |= BIT(5); //TEST_EN = 1
    SFR(P3_STRC32K_CON0,   2,  3,  0b000); //200ppm
    // SFR(P3_STRC32K_CON0,   2,  3,  0b011); //TEST_EN = 1

    SFR(P3_STRC32K_CON0,   6,  1,  0); //TEST_S0
    SFR(P3_STRC32K_CON0,   4,  1,  0); //RTMP_S2
}
/********选择SYSPLL和BTPLL使用的时钟源******/
// #define SYSPLL_OSC_BTPLL_OSC      	0	//晶振流程
// #define SYSPLL_LCO_BTPLL_LCO      	1	//免晶振流程
// #define SYSPLL_LRC_BTPLL_LCO_H      2	//免晶振流程,使用硬件数LRC
// #define SYSPLL_LRC_BTPLL_LCO_S      3	//免晶振流程,使用软件数LRC
// #define SYSPLL_OSC_BTPLL_LCO      	4	//免晶振流程,测试用(暂时有问题)
// #define SYS_BTPLL_OSC_FER_OFS      	5	//免晶振流程,但是syspll和btpll都用晶振
u8 efuse_Frequency_offset_tracking = 0;//NO_OSC_MODE;
u8 get_cfg_Frequency_offset_tracking()
{
#if CONFIG_PLL_SOURCE_USING_LRC
    u8 src = TCFG_CLOCK_SYS_PLL_SRC;
    if (src == PLL_REF_LRC) { //lrc24m
        efuse_Frequency_offset_tracking = SYSPLL_LRC_BTPLL_LCO_H;
    } else if (src == PLL_REF_LCO) { //lco
        efuse_Frequency_offset_tracking = SYSPLL_LCO_BTPLL_LCO;
    } else { //error
        efuse_Frequency_offset_tracking = SYSPLL_LCO_BTPLL_LCO;
    }
#else
    //src:osc
    efuse_Frequency_offset_tracking = SYSPLL_OSC_BTPLL_OSC;
#endif
    return efuse_Frequency_offset_tracking;
}

#if TCFG_FAST_BOOT_SOFF
__attribute__((noreturn))
void c_main(int cfg_addr)
{
    u8 is_enter_bt = 0;
    u8 data1 = 0;
    u8 data2 = 0;
    u8 data3 = 0;
    u8 data4 = 0;

    u8 p33_reset_flag = p33_rx_1byte(P3_SFLAG0);
    struct maskrom_argv mask_argv = {0};
    mask_argv.pchar = (void *)putchar;
    mask_argv.exp_hook = (void *)exception_analyze;
    mask_argv.udelay = udelay;
    mask_init(&mask_argv);

#if TCFG_UART0_ENABLE
    log_init(TCFG_UART0_BAUDRATE);
#endif
    efuse_init();
#ifdef CONFIG_SDK_DEBUG_LOG
    sdk_cpu_debug_main_init();
#endif
    log_info("hello world AW33N fast-foot-soff demo\n");

    extern void exception_irq_handler(void);
    HWI_Install(1, (u32)exception_irq_handler, 7) ;
    emu_init();
    /*默认把低功耗部分代码加载到power overlay段*/
    lowpower_init();
    power_early_flowing();
    if (is_reset_source(P33_POWER_RETURN)) {
        p33_sfr_read_byte(&data1, &data2, &data3, &data4);
        log_info("p33_data[0x%x 0x%x 0x%x 0x%x]", data1, data2, data3, data4);
    } else {
        data1 = 0;
        data2 = 0;
        data3 = 0;
        data4 = 0; //非唤醒方式，则清零p33寄存器，记忆胎压数据为0
    }

    /* 此处添加读取传感器数据 */

    data1++;
    data2++;
    data3++;
    data4++;
    p33_sfr_save_byte(data1, data2, data3, data4);
    p33_sfr_read_byte(&data1, &data2, &data3, &data4);
    log_info("p33_data[0x%x 0x%x 0x%x 0x%x]", data1, data2, data3, data4);
    // 读完上次记忆在p33寄存器的，就要执行iic读胎压传感器数据，比对数据，设置是否进入蓝牙模式

    // 模拟操作：
    if ((data1 % 3) == 0) { // 每唤醒几次，进一次蓝牙模式
        log_info("system_reset_flag:%d", RESET_CLK_BT);
        /* system_reset_flag(RESET_CLK_BT); // 要进蓝牙，需要执行这个之后 */
    }
    if (is_reset_source(SYS_POWER_LV0_RST)) {
        log_info("P33_LV0_RST -> SYS_POWER_LV0_RST");
        if (p33_reset_flag == RESET_CLK_BT) {
            log_info("P33_LV0_RST -> RESET_CLK_BT");
        }
        is_enter_bt = 1; //非唤醒方式和上电，需要执行一次时钟初始化全流程
    }
    log_info("p33_reset_flag:0x%x", p33_reset_flag);
    log_info("is_enter_bt:%d", is_enter_bt);
    board_init();
    my_malloc_init();

    clk_voltage_init(TCFG_CLOCK_MODE, DVDD_VOL_129V);

    if (is_enter_bt) {
        log_info("clk_early_init");
        board_adc_init();
        flash_system_init(); // SDFILE 初始化
        syscfg_tools_init();
        clk_early_init(TCFG_CLOCK_SYS_PLL_SRC, TCFG_CLOCK_OSC_HZ, TCFG_CLOCK_SYS_PLL_HZ); // 2.4ms
    } else {
        log_info("clk_fast_early_init");
        extern void clk_fast_early_init(u32 pll_frequency);
        clk_fast_early_init(TCFG_CLOCK_SYS_PLL_HZ);
    }


    wdt_init(WDT_8S);
    /* wdt_close(); */
    tick_timer_init();
    log_info("~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~");
    log_info("       bd57 setup fast-boot-soff demo %s %s", __DATE__, __TIME__);
    log_info("~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~");
    log_info("chip version: 0x%x", get_chip_version());
    sdk_verison_info();

    ///<---- for lco bt test
    void lco_mode_fpga_init(void);
    lco_mode_fpga_init();
    /* strc32k_test_init(); */
    clock_dump();
    efuse_dump();
    //osc 牵引失败
    if (osc_1pin_sta == 0) { //牵引起振失败
        /* power_set_soft_poweroff(); */
    }
    sys_timer_init();
    board_power_init();
    if (is_enter_bt) {
        system_init();
    }
    power_later_flowing();

    if (is_enter_bt) {
        int save_xosc_hcstrim2vm();
        save_xosc_hcstrim2vm();
    }
    //osc 牵引失败
    /* if ((config_xosc_1pin_en) && (get_osc_1pin_sta() == 0)) { //牵引起振失败 */
    /*     power_set_soft_poweroff(); */
    /* } */

    if (is_reset_source(SYS_POWER_LV0_RST) && (p33_reset_flag == RESET_CLK_BT)) {
        log_info("P33_LV0_RST -> SYS_POWER_LV0_RST RESET_CLK_BT");
    } else {
        //非唤醒模式直接关机
        rtc_lptmr_wakeup_enable(1000 * 5); // 10s定时唤醒
        power_set_soft_poweroff(); //此处关机正常，最早能关机的地方
    }
    app_main();
    wdt_close();
    while (1) {
        ;
    }

}
#else
__attribute__((noreturn))
void c_main(int cfg_addr)
{
    struct maskrom_argv mask_argv = {0};
    mask_argv.pchar = (void *)putchar;
    mask_argv.exp_hook = (void *)exception_analyze;
    mask_argv.udelay = udelay;
    mask_init(&mask_argv);

#if TCFG_UART0_ENABLE
    log_init(TCFG_UART0_BAUDRATE);
#endif

    efuse_init();

#ifdef CONFIG_SDK_DEBUG_LOG
    sdk_cpu_debug_main_init();
#endif

    log_info("hello world AW33N\n");

    extern void exception_irq_handler(void);

    HWI_Install(1, (u32)exception_irq_handler, 7) ;
    emu_init();

    //P3_ANA_FLOW3 &= ~BIT(0);// cls-lvd
    /* 默认把低功耗部分代码加载到power overlay段 */
    lowpower_init();
    power_early_flowing();

    /* adc: */
    board_init();
    /* vm */

    my_malloc_init();
    flash_system_init(); //SDFILE 初始化
    syscfg_tools_init();

    clk_voltage_init(TCFG_CLOCK_MODE, DVDD_VOL_129V);

    //初始化时钟
    clk_early_init(TCFG_CLOCK_SYS_PLL_SRC, TCFG_CLOCK_OSC_HZ, TCFG_CLOCK_SYS_PLL_HZ);

    if ((get_cfg_Frequency_offset_tracking() == SYSPLL_OSC_BTPLL_OSC) || (get_cfg_Frequency_offset_tracking() == SYSPLL_OSC_BTPLL_LCO) || (get_cfg_Frequency_offset_tracking() == SYS_BTPLL_OSC_FER_OFS)) {

    } else if (get_cfg_Frequency_offset_tracking() == SYSPLL_LCO_BTPLL_LCO) {

    } else if ((get_cfg_Frequency_offset_tracking() == SYSPLL_LRC_BTPLL_LCO_H) || (get_cfg_Frequency_offset_tracking() == SYSPLL_LRC_BTPLL_LCO_S)) {

    }

    wdt_init(WDT_8S);


    tick_timer_init();


    log_info("~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~");
    log_info("       bd57 setup %s %s", __DATE__, __TIME__);
    log_info("~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~");
    log_info("chip version: 0x%x", get_chip_version());
    sdk_verison_info();

    /* /<---- for lco bt test */
#ifdef CONFIG_FPGA_ENABLE
    void lco_mode_fpga_init(void);
    lco_mode_fpga_init();
#endif

    /* strc32k_test_init(); */

    clock_dump();
    efuse_dump();

    /* osc 牵引失败 */
    if (osc_1pin_sta == 0) { //牵引起振失败
        /* power_set_soft_poweroff(); */
    }

    sys_timer_init();

    board_power_init();

    system_init();
    power_later_flowing();

    int save_xosc_hcstrim2vm();
    save_xosc_hcstrim2vm();
    /* osc 牵引失败 */
    /* if ((config_xosc_1pin_en) && (get_osc_1pin_sta() == 0)) { //牵引起振失败 */
    /* power_set_soft_poweroff(); */
    /* } */


    app_main();
    wdt_close();
    while (1) {
        ;
    }

}
#endif

#if 0   //蓝牙底层状态io debug
void ble_rx_irq_iodebug_in(void)
{
    JL_PORTA->DIR &= ~BIT(0);
    JL_PORTA->OUT |=  BIT(0);
}
void ble_rx_irq_iodebug_out(void)
{
    JL_PORTA->OUT &= ~BIT(0);
}
void btstack_iodebug_in(void)
{
    JL_PORTA->DIR &= ~BIT(1);
    JL_PORTA->OUT |=  BIT(1);
}
void btstack_iodebug_out(void)
{
    JL_PORTA->OUT &= ~BIT(1);
}
#else
void ble_rx_irq_iodebug_in(void)
{
}
void ble_rx_irq_iodebug_out(void)
{
}
void btstack_iodebug_in(void)
{
}
void btstack_iodebug_out(void)
{
}
#endif



