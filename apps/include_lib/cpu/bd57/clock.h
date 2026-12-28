#ifndef _CLOCK_H_
#define _CLOCK_H_
#include "typedef.h"
// #include "asm/clock_define.h"

/*
 * system enter critical and exit critical handle
 * */
struct clock_critical_handler {
    void (*enter)();
    void (*exit)();
};

#define HSB_CRITICAL_HANDLE_REG(name, enter, exit) \
	const struct clock_critical_handler hsb_##name \
		 SEC_USED(.hsb_critical_txt) = {enter, exit};

extern struct clock_critical_handler hsb_critical_handler_begin[];
extern struct clock_critical_handler hsb_critical_handler_end[];

#define list_for_each_loop_hsb_critical(h) \
	for (h=hsb_critical_handler_begin; h<hsb_critical_handler_end; h++)

#define LSB_CRITICAL_HANDLE_REG(name, enter, exit) \
	const struct clock_critical_handler lsb_##name \
		 SEC_USED(.lsb_critical_txt) = {enter, exit}

extern struct clock_critical_handler lsb_critical_handler_begin[];
extern struct clock_critical_handler lsb_critical_handler_end[];

#define list_for_each_loop_lsb_critical(h) \
	for (h=lsb_critical_handler_begin; h<lsb_critical_handler_end; h++)

/********************************LC_MODE**********************************/
#define LCO_TRIM_DELTA_F		0//(efuse_get_lco_btrx_freq())
#define LCO48M_CENTER_FREQ      (47627118 + LCO_TRIM_DELTA_F)    // lco targer

#define XOSC_CENTER_FREQ        24000000

/********选择SYSPLL和BTPLL使用的时钟源******/
#define SYSPLL_OSC_BTPLL_OSC      	0	//晶振流程
#define SYSPLL_LCO_BTPLL_LCO      	1	//免晶振流程
#define SYSPLL_LRC_BTPLL_LCO_H      2	//免晶振流程,使用硬件数LRC
#define SYSPLL_LRC_BTPLL_LCO_S      3	//免晶振流程,使用软件数LRC
#define SYSPLL_OSC_BTPLL_LCO      	4	//免晶振流程,测试用(暂时有问题)
#define SYS_BTPLL_OSC_FER_OFS      	5	//免晶振流程,但是syspll和btpll都用晶振
/*************************************************************************/

enum CLK_OUT_SOURCE {
    CLK_OUT_DISABLE,
    CLK_OUT_RC16M,
    CLK_OUT_STRC_32K,
    CLK_OUT_RC250K,
    CLK_OUT_HSB,
    CLK_OUT_LSB,
    CLK_OUT_STD_12M,
    CLK_OUT_STD_24M,
    CLK_OUT_STD_48M,
    CLK_OUT_PLL_96M,
    CLK_OUT_BTOSC_24M,
    CLK_OUT_BTOSC_48M,
    CLK_OUT_SYSPLL_D3P5,
    CLK_OUT_SYSPLL_D2P5,
    CLK_OUT_SYSPLL_D2P0,
    CLK_OUT_SYSPLL_D1P5,
    CLK_OUT_SYSPLL_D1P0,
    CLK_OUT_WAT_CLK,
    CLK_OUT_RING_CLK0,
    CLK_OUT_RING_CLK1,
    CLK_OUT_P33_DBG_CLK,
    CLK_OUT_USB_CLK,
    CLK_OUT_LRC_24M,
    CLK_OUT_LCO_48M,
    CLK_OUT_RF_CLKO75M,
    CLK_OUT_DPLL_D1P0,
};
enum CLK_OUT2_SOURCE {
    CLK_OUT2_DISABLE,
};


#define MHz_UNIT    (1000000L)
#define KHz_UNIT    (1000L)
#define MHz	        (1000000L)


enum clk_mode {
    CLOCK_MODE_ADAPTIVE = 0,//自适应
    CLOCK_MODE_USR,//用户自定义
};

enum pll_ref_source {
    PLL_REF_XOSC,       //外部晶振，单端模式
    PLL_REF_XOSC_DIFF,  //外部晶振，差分模式
    PLL_REF_LRC,
    PLL_REF_LCO,
    PLL_REF_HRC,
    PLL_REF_RTC_OSC,
    PLL_REF_XCLK,
    PLL_REF_XOSC32K, //外部晶振  lrc
    PLL_REF_XOSC32K_DPLL, //外部晶振  lrc
};


enum syspll_ref_sel {
    SYSPLL_REF_SEL_PAT_CLK,
    SYSPLL_REF_SEL_RC_16M,
    SYSPLL_REF_SEL_EXT_CLK,
    SYSPLL_REF_SEL_BTOSC_24M,
    SYSPLL_REF_SEL_LCO_48M_ORG,
    SYSPLL_REF_SEL_LRC_24M,
    SYSPLL_REF_SEL_DIS0,
};


#define CLK_CPU_BPU_MODE_EN    0//分支预测使能
#define CLK_SFC_DTR_MODE_EN    0//dtr功能
#define CLK_READ_INI_LRC_EN    0//read ini lrc功能

void lrc_init(void);
void lrc200k_init();
void xosc_2pin_init_stable(); //fast mode 24M
void xosc_2pin_init_normal(); //normal mode 24M
void xosc_1pin_init_stable(); //fast mode 24M
void xosc_1pin_init_normal(); //normal mode 24M
u8 btosc_1pin_cfg(u32 lrc_freq);
u8 get_osc_1pin_sta();
void strc_trim_start(void *priv);
void clk_voltage_init(u8 mode, u8 sys_dvdd);
int clk_early_init(enum pll_ref_source pll_ref, u32 ref_frequency, u32 pll_frequency);
int clk_set(const char *name, int clk);
int clk_get(const char *name);
void clock_set_sfc_max_freq(u32 max_freq);
void clock_set_p33_max_freq(u32 max_freq);
void clock_bt_init();
void update_vdd_table(u8 val);

u32 sys_clock_get(void);
void clock_dump(void);

enum pll_sys_clk_div {
    PLL_SYS_DIV1 = 0,
    PLL_SYS_DIV3,
    PLL_SYS_DIV5,
    PLL_SYS_DIV7,

    PLL_SYS_DIV1X2 = 4,
    PLL_SYS_DIV3X2,
    PLL_SYS_DIV5X2,
    PLL_SYS_DIV7X2,

    PLL_SYS_DIV1X4 = 8,
    PLL_SYS_DIV3X4,
    PLL_SYS_DIV5X4,
    PLL_SYS_DIV7X4,

    PLL_SYS_DIV1X8 = 12,
    PLL_SYS_DIV3X8,
    PLL_SYS_DIV5X8,
    PLL_SYS_DIV7X8,
};
u8 hw_pll_get_pllen_sta(void);//1:pll en;  0:pll dis

void clk_out0(u8 gpio, enum CLK_OUT_SOURCE clk, enum pll_sys_clk_div div, u32 div512);
void clk_out1(u8 gpio, enum CLK_OUT_SOURCE clk, enum pll_sys_clk_div div, u32 div512);
// void clk_out0(u8 gpio, enum CLK_OUT_SOURCE clk);
// void clk_out1(u8 gpio, enum CLK_OUT_SOURCE clk);
//void clk_out2(u8 gpio, enum CLK_OUT2_SOURCE clk, u32 div);
void clk_out0_close(u8 gpio);
void clk_out1_close(u8 gpio);
//void clk_out2_close(u8 gpio);

void delay(u32 cnt);
void udelay(u32 us);
void mdelay(u32 ms);
void rc_udelay(u32 us);
u32 get_sys_us_cnt(void);


void fast_boot_mode_clk(void);
extern void IcuPfetchRegion(u32 *beg, u32 len);

enum xosc_oe_type {
    // con1:
    XOSC_OE_CK1X = 0x01,
    XOSC_OE_CK2X = 0x02,
    XOSC_OE_PMU = 0x20,
    XOSC_OE_AUD = 0x100,
    XOSC_OE_BT_ADC_1XOE = 0x4000,
    XOSC_OE_BT_ADC_2XOE = 0x8000,
    XOSC_OE_BT_DAC_1XOE = 0x40000,
    XOSC_OE_BT_DAC_2XOE = 0x80000,
    XOSC_OE_BTPLL = 0x400000,
    XOSC_OE_TEST = 0x2000000,
    // XOSC_OE_SYS = 0x0120,
    // con2:
};
void xosc_oe_set(enum xosc_oe_type oe_type, u8 en);


void clock_enter_sleep_prepare();
void clock_exit_sleep_post();


void clock_adaptive_sw(u32 sw);

u32 clk_set_max_frequency(u32 freq);


enum sfc_clock_src clock_get_sfc_clk_src();
u32 clock_get_sfc_clk_div();
void sys_clock_enter_sleep();

#endif

