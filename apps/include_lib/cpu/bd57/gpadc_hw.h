#ifndef  __GPADC_HW_H__
#define  __GPADC_HW_H__
#include "gpadc_hw_v11.h"
#include "typedef.h"
#include "gpio.h"
#include "clock.h"
#include "asm/power_interface.h"

//
// ===============================
// 通道层级定义
// ===============================
enum {
    ADC_MAIN_DMUX = 0b001,
    ADC_MAIN_AMUX = 0b010,
    ADC_MAIN_TMUX = 0b111,      //for test
};

enum {
    ADC_ASEL_BT_TEST_LV  = 0b0000,
    ADC_ASEL_PMU_TEST    = 0b0010,
    ADC_ASEL_STRC32K     = 0b0011,
    ADC_ASEL_SYSPLL_192M = 0b0101,
    ADC_ASEL_LCO         = 0b0110,
    ADC_ASEL_XOSC        = 0b1000,
    ADC_ASEL_LCO_TEST    = 0b1001,
    ADC_ASEL_LRC24M_TEST = 0b1010,
};

enum {
    PMU_MAIN_BG             = 0b0000,
    PMU_MAIN_VTEMP          = 0b0100,
    PMU_MAIN_VPWR_4         = 0b0101,
    PMU_MAIN_IOVDD_4        = 0b0110,
    PMU_MAIN_IOVDD_2        = 0b0111,
    PMU_MAIN_DCVDD          = 0b1010,
    PMU_MAIN_DVDD           = 0b1011,
    PMU_MAIN_WVDD           = 0b1101,
};

enum {
    PMU_SUB_WVBG0  = 0b00,
    PMU_SUB_MVBG08 = 0b01,
    PMU_SUB_LVDVBG = 0b10,
    PMU_SUB_WVBG1  = 0b11,
};

//
// ===============================
// ADC 通道枚举表
// ===============================
enum AD_CH {
    // --- IO 通道 ---
    AD_CH_IO_PA0  = ADC_IO_CHANNEL_CODE(0),
    AD_CH_IO_PA1  = ADC_IO_CHANNEL_CODE(1),
    AD_CH_IO_PA2  = ADC_IO_CHANNEL_CODE(2),
    AD_CH_IO_PA3  = ADC_IO_CHANNEL_CODE(3),
    AD_CH_IO_PA4  = ADC_IO_CHANNEL_CODE(4),
    AD_CH_IO_PA5  = ADC_IO_CHANNEL_CODE(5),
    AD_CH_IO_PA6  = ADC_IO_CHANNEL_CODE(6),
    AD_CH_IO_PA7  = ADC_IO_CHANNEL_CODE(7),
    AD_CH_IO_PB1  = ADC_IO_CHANNEL_CODE(8),
    AD_CH_IO_PA9  = ADC_IO_CHANNEL_CODE(9),
    AD_CH_IO_PA10 = ADC_IO_CHANNEL_CODE(10),
    AD_CH_IO_PA13 = ADC_IO_CHANNEL_CODE(11),
    AD_CH_IO_PA14 = ADC_IO_CHANNEL_CODE(12),
    AD_CH_IO_PA15 = ADC_IO_CHANNEL_CODE(13),
    AD_CH_IO_DP   = ADC_IO_CHANNEL_CODE(14),
    AD_CH_IO_DM   = ADC_IO_CHANNEL_CODE(15),

    // --- BT  ---
    AD_CH_BT = ADC_BT_CHANNEL_CODE(0),

    // --- CLK  ---
    AD_CH_CLK_LCO      = ADC_CLK_CHANNEL_CODE(ADC_ASEL_LCO, 0),
    AD_CH_CLK_LCO_TEST = ADC_CLK_CHANNEL_CODE(ADC_ASEL_LCO_TEST, 0),
    AD_CH_CLK_XOSC     = ADC_CLK_CHANNEL_CODE(ADC_ASEL_XOSC, 0),
    AD_CH_CLK_LRC24M   = ADC_CLK_CHANNEL_CODE(ADC_ASEL_LRC24M_TEST, 0),

    // --- PMU  ---
    AD_CH_PMU_WVBG0  = ADC_PMU_CHANNEL_CODE(PMU_MAIN_BG, PMU_SUB_WVBG0),
    AD_CH_PMU_MVBG08 = ADC_PMU_CHANNEL_CODE(PMU_MAIN_BG, PMU_SUB_MVBG08),
    AD_CH_PMU_LVDVBG = ADC_PMU_CHANNEL_CODE(PMU_MAIN_BG, PMU_SUB_LVDVBG),
    AD_CH_PMU_WVBG1  = ADC_PMU_CHANNEL_CODE(PMU_MAIN_BG, PMU_SUB_WVBG1),

    AD_CH_PMU_VTEMP  = ADC_PMU_CHANNEL_CODE(PMU_MAIN_VTEMP, 0),
    AD_CH_PMU_VPWR_4 = ADC_PMU_CHANNEL_CODE(PMU_MAIN_VPWR_4, 0),
    AD_CH_PMU_IOVDD_4 = ADC_PMU_CHANNEL_CODE(PMU_MAIN_IOVDD_4, 0),
    AD_CH_PMU_IOVDD_2 = ADC_PMU_CHANNEL_CODE(PMU_MAIN_IOVDD_2, 0),
    AD_CH_PMU_DCVDD  = ADC_PMU_CHANNEL_CODE(PMU_MAIN_DCVDD, 0),
    AD_CH_PMU_DVDD   = ADC_PMU_CHANNEL_CODE(PMU_MAIN_DVDD, 0),
    AD_CH_PMU_WVDD   = ADC_PMU_CHANNEL_CODE(PMU_MAIN_WVDD, 0),

    // --- 虚拟通道，不做adc采样，直接返回adc的最大量程 ---
    AD_CH_IOVDD = -1,
};

#define     AD_CH_IO_BASE   AD_CH_IO_PA0

#define     ADC_CLK_MAX     500*1000 //ADC时钟最高支持频率 默认8M, vbg+vbat+vtemp+io 时间在50us左右
#define     ADC_VBG_CENTER        800
#define     ADC_VBG_TRIM_STEP     0
#define     ADC_VBG_DATA_WIDTH    0

extern const u8 gpadc_battery_mode;
extern const u32 gpadc_ch_power;
extern const u8 gpadc_ch_power_div;
extern const u8 gpadc_power_supply_mode;

#define AD_CH_PMU_VBG   AD_CH_PMU_MVBG08
#define AD_CH_LDOREF    AD_CH_PMU_MVBG08
#define AD_CH_PMU_VPWR   AD_CH_PMU_VPWR_4
#define AD_CH_PMU_VBAT  gpadc_ch_power
#define AD_CH_PMU_VBAT_DIV  gpadc_ch_power_div


#define ADC_PMU_VBG_TEST_SEL(x)     P33_CON_SET(P3_PMU_ADC0, 4, 2, x)
#define ADC_PMU_VBG_TEST_EN(x)      P33_CON_SET(P3_PMU_ADC0, 3, 1, x)
#define ADC_PMU_VBG_BUFFER_EN(x)    P33_CON_SET(P3_PMU_ADC0, 2, 1, x)
#define ADC_PMU_DET_OE(x)           P33_CON_SET(P3_PMU_ADC0, 1, 1, x)
#define ADC_PMU_TOADC_EN(x)         P33_CON_SET(P3_PMU_ADC0, 0, 1, x)

#define ADC_PMU_CHANNEL_ADC(x)      P33_CON_SET(P3_PMU_ADC1, 0, 4, x)//PMU_TEST_S3-0

#define ADC_PMU_CH_CLOSE()  {   ADC_PMU_DET_OE(0);\
                                ADC_PMU_TOADC_EN(0);\
                                ADC_PMU_VBG_TEST_EN(0);\
                            }


#endif  /*GPADC_HW_H*/

