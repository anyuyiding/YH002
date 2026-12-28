#include "asm/power_interface.h"
#include "uart_debug.h"
#include "gpio.h"
#include "app_config.h"
#include "start/init.h"
#include "syscfg_id.h"
#include "clock_hw.h"
#include "clock.h"
#include "sys_timer.h"
#include "rtc/rtc_dev.h"

//-------------------------------------------------------------------
/*config
 */
#ifdef CONFIG_DEBUG_ENABLE
#define CONFIG_UART_DEBUG_ENABLE	1
#else
#define CONFIG_UART_DEBUG_ENABLE	0
#endif
#ifdef TCFG_UART0_TX_PORT
#define CONFIG_UART_DEBUG_PORT		TCFG_UART0_TX_PORT
#else
#define CONFIG_UART_DEBUG_PORT		-1
#endif

#define DO_PLATFORM_UNINITCALL()			do_platform_uninitcall()
#define GPIO_CONFIG_UNINIT()				//gpio_config_uninit()
#define SET_SOFT_RESET_FLAG(flag)	p33_tx_1byte(P3_SFLAG0, flag)

static void (*sleep_exit_callback_api)(void);

void sleep_set_exit_call_api(void *call_api)
{
    sleep_exit_callback_api = call_api;
}

static void (*sleep_enter_callback_api)(void);

void sleep_set_enter_call_api(void *call_api)
{
    sleep_enter_callback_api = call_api;
}
#if 0
//函数要常驻ram,powerdown/poweroff call back
AT(.power_driver.text.cache.L1)
void power_dcdc_io_control(u8 enable_sw)
{
    //1. PA13作为外部DCDC是使能脚（上拉1M电阻控制打开DCDC，下拉1M电阻控制关闭DCDC）
    //2. PA13默认开下拉1M（关闭DCDC），芯片IOVDD设置为2V输出来跑
    if (enable_sw) {
        //SYS_IO_DEBUG_H(A, 7);
        //上拉1M电阻控制打开DCDC
        //gpio_set_mode(IO_PORTA_13, PORT_INPUT_PULLUP_1M);
        SFR(JL_PORTA->PU, 13 * 2, 2, 3); //3:level3
        SFR(JL_PORTA->PD, 13 * 2, 2, 0); //3:level0
        JL_PORTA->DIR |= BIT(13);
        JL_PORTA->DIE |= BIT(13);
        JL_PORTA->DIEH |= BIT(13);

    } else {
        //SYS_IO_DEBUG_L(A, 7);
        //下拉1M电阻控制打开DCDC
        //gpio_set_mode(IO_PORTA_13, PORT_INPUT_PULLDOWN_1M);
        SFR(JL_PORTA->PU, 13 * 2, 2, 0); //3:level0
        SFR(JL_PORTA->PD, 13 * 2, 2, 3); //3:level3
        JL_PORTA->DIR |= BIT(13);
        JL_PORTA->DIE |= BIT(13);
        JL_PORTA->DIEH |= BIT(13);
    }
}
#endif

LP_RUNCODE_AT(.lp_running.bsp.text)
static void usb_high_res()
{
    gpio_set_mode(PORTUSB, 0xffff, PORT_HIGHZ);
}

/*-----------------------------------------------------------------------
 *进入、退出低功耗函数回调状态，函数单核操作、关中断，请勿做耗时操作
 *
 */
static u32 usb_io_con = 0;
LP_RUNCODE_AT(.lp_running.bsp.text)
void sleep_enter_callback(u8 step)
{
#if KEY_MATRIX_EN
    extern void set_matrixkey_row_port_output();
    // 矩阵按键进低功耗前先把行IO拉低使其可以被唤醒
    set_matrixkey_row_port_output();
#endif
    /* 此函数禁止添加打印 */
    putchar('<');
    if (sleep_enter_callback_api) {
        sleep_enter_callback_api();
    }

    //USB IO打印引脚特殊处理
#if (CONFIG_UART_DEBUG_ENABLE && ((CONFIG_UART_DEBUG_PORT == IO_PORT_DP) || (CONFIG_UART_DEBUG_PORT == IO_PORT_DM)))
    usb_io_con = JL_PORTUSB->DIR;
#endif

    //配高阻需根据外围电路设计来决定
   // usb_high_res();

    //SYS_IO_DEBUG_H(A, 6);

}

LP_RUNCODE_AT(.lp_running.bsp.text)
void sleep_exit_callback(u32 usec)
{
    //USB IO打印引脚特殊处理
#if (CONFIG_UART_DEBUG_ENABLE && ((CONFIG_UART_DEBUG_PORT == IO_PORT_DP) || (CONFIG_UART_DEBUG_PORT == IO_PORT_DM)))
    JL_PORTUSB->DIR = usb_io_con;
#endif

    putchar('>');

    if (sleep_exit_callback_api) {
        sleep_exit_callback_api();
    }

    //SYS_IO_DEBUG_L(A, 6);
}

static void __mask_io_cfg()
{
    struct app_soft_flag_t app_soft_flag = {0};
    app_soft_flag.sfc_fast_boot = SFC_FAST_BOOT_ENABLE;
    mask_softflag_config(&app_soft_flag);
}

u8 power_soff_callback()
{
    DO_PLATFORM_UNINITCALL();

    return 0;
}

void board_set_soft_poweroff()
{
    __mask_io_cfg();

    GPIO_CONFIG_UNINIT();
}

//power_set_soft_poweroff 处理回调
int power_set_soft_poweroff_hook(void)
{
#if 0//to do

    if (get_osc_1pin_sta() == 0) {
        vir_rtc_wakeup_enable(osc_1pin_soff_wkup_time);//softoff定时唤醒配置，wkup_ms单位:ms

    }
#endif

    //睡眠前做预擦除动作
    //sysmem_pre_erase_api();

    //check overlay
    sleep_overlay_check_reload();
    return 0;
}

void power_early_flowing()
{
    PORT_TABLE(g);

    init_boot_rom();

    /* printf("get_boot_rom(): %d", get_boot_rom()); */

    //默认关闭MCLR
    p33_mclr_sw(0);

    // 默认关闭长按复位0，由key_driver配置
    gpio_longpress_pin0_reset_config(IO_PORTA_03, 0, 0, 1, PORT_INPUT_PULLUP_10K);
    //长按复位1默认配置8s，写保护
    //gpio_longpress_pin1_reset_config(IO_LDOIN_DET, 1, 8, 1);

#if CONFIG_UART_DEBUG_ENABLE
    PORT_PROTECT(CONFIG_UART_DEBUG_PORT);
#endif
#if KEY_AD_EN
    PORT_PROTECT(AD_KEY_IO);
#endif
    power_early_init((u32)gpio_config);
}

int power_later_flowing()
{
    /* printf("%s", __func__); */
    pmu_trim(0, 0);

    power_later_init(0);

#if TCFG_FAST_BOOT_SOFF
    if (!is_reset_source(P33_POWER_RETURN)) {
        strc_trim_flow();
    }
#else
    strc_trim_flow();
#endif


#if 0
    JL_PORTA->DIR &= ~BIT(6);
    //clock out0
    SFR(JL_LSBCLK->CLK_OUT0, 0, 5, 4);
    //och0->cross
    JL_OMAP->PA6_OUT = FO_GP_OCH0;
    //och0->clk_out
    SFR(JL_IOMC->OCH_IOMC0, 0, 8, 5);

    JL_LSBCLK->CLK_OUT0 |= BIT(9);

    printf("clk_out test!\n");

    void lrc24m_dump();
    lrc24m_dump();

    while (1) {
        /*JL_PORTA->OUT ^= BIT(5);	*/
    }
#endif
    return 0;
}

int p33_sfr_save_byte(u8 d1, u8 d2, u8 d3, u8 d4)
{
    // P3_SFLAG0 - P3_SFLAG7 SDK已用，客户不能用
    p33_tx_1byte(P3_SFLAG8, d1);
    p33_tx_1byte(P3_SFLAG9, d2);
    p33_tx_1byte(P3_SFLAGA, d3);
    p33_tx_1byte(P3_SFLAGB, d4);
    // 只剩下4个可以用
    return 0;

}

int p33_sfr_read_byte(u8 *d1, u8 *d2, u8 *d3, u8 *d4)
{
    *d1 = p33_rx_1byte(P3_SFLAG8);
    *d2 = p33_rx_1byte(P3_SFLAG9);
    *d3 = p33_rx_1byte(P3_SFLAGA);
    *d4 = p33_rx_1byte(P3_SFLAGB);
    return 0;
}

AT_VOLATILE_RAM_CODE_POWER
void system_reset_flag(enum RESET_FLAG flag) //跟上电一样,p33寄存器跟ram数据会丢失
{
    SET_SOFT_RESET_FLAG(flag);
    P33_CON_SET(P3_PR_PWR, 3, 1, 1);
}


//late_initcall(power_later_flowing);
