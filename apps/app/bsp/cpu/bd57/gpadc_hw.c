#include "gpadc.h"

#define LOG_TAG_CONST       GPADC
#define LOG_TAG             "[GPADC]"
#define LOG_ERROR_ENABLE
#define LOG_DEBUG_ENABLE
#define LOG_INFO_ENABLE
#define LOG_CLI_ENABLE
#include "debug.h"

const static u8 adc_ch_io_table[16] = {
    IO_PORTA_00,
    IO_PORTA_01,
    IO_PORTA_02,
    IO_PORTA_03,
    IO_PORTA_04,
    IO_PORTA_05,
    IO_PORTA_06,
    IO_PORTA_07,
    IO_PORTB_01,
    IO_PORTA_09,
    IO_PORTA_10,
    IO_PORTA_13,
    IO_PORTA_14,
    IO_PORTA_15,
    IO_PORT_DP,
    IO_PORT_DM,
};

u32 adc_io2ch(int gpio)
{
    for (u8 i = 0; i < ARRAY_SIZE(adc_ch_io_table); i++) {
        if (adc_ch_io_table[i] == gpio) {
            return AD_CH_IO_BASE + i;
        }
    }
    log_error("add_adc_ch io error!!! change other io_port!!!\n");
    return 0xffffffff; //未找到支持ADC的IO
}

static u8 adc_clk_div = 7; //adc时钟分频系数档位
extern const u32 lib_adc_clk_max;

static void clock_critical_enter(void)
{
}
void adc_adjust_div(void)
{
    const u8 adc_div_table[] = {1, 6, 12, 24, 48, 72, 96, 128};
    const u32 lsb_clk = clk_get("lsb");
    if (lsb_clk == 0) {
        return;
    }
    const u32 adc_clk_max = MIN(ADC_CLK_MAX, lib_adc_clk_max);
    for (int i = 0; i < ARRAY_SIZE(adc_div_table); i++) {
        if (lsb_clk / adc_div_table[i] <= adc_clk_max) {
            adc_clk_div = i;
            break;
        }
    }
}
LSB_CRITICAL_HANDLE_REG(gpadc, clock_critical_enter, adc_adjust_div);

u8 adc_get_clk_div()
{
    return adc_clk_div;
}

void adc_pmu_vbg_enable()
{
    ADC_PMU_VBG_BUFFER_EN(1);
    udelay(50);
    ADC_PMU_VBG_TEST_EN(1);
}
void adc_pmu_vbg_disable()
{
    ADC_PMU_VBG_TEST_EN(0);
    udelay(50);
    ADC_PMU_VBG_BUFFER_EN(0);
}
static void adc_pmu_ch_select(u32 ch)
{
    u8 pmu_ch = ADC_GET_NEXT_MAIN(ch);
    u8 vbg_ch = ADC_GET_NEXT_SUB(ch);
    /* printf("pmu_ch: %x vbg_ch: %x",pmu_ch,vbg_ch); */
    if (pmu_ch == 0) {  //VBG通道
        ADC_PMU_VBG_TEST_EN(1);
        ADC_PMU_VBG_TEST_SEL(vbg_ch);
    }
    ADC_PMU_CHANNEL_ADC(pmu_ch);
    ADC_PMU_DET_OE(1);
    ADC_PMU_TOADC_EN(1);
}

void adc_ana_ch_sel(enum AD_CH ch, struct gpadc_con_t *adc_con)
{
    u32 adc_mux_sel = ADC_GET_MAIN(ch);
    u32 adc_asel = ADC_GET_SUB(ch);
    u32 ch_sel = ADC_GET_NEXT(ch);
    if (adc_mux_sel == ADC_MAIN_AMUX) {
        switch (adc_asel) {
        case ADC_ASEL_BT_TEST_LV:
            break;
        case ADC_ASEL_LCO:
            break;
        case ADC_ASEL_XOSC:
            break;
        case ADC_ASEL_LCO_TEST:
            break;
        case ADC_ASEL_LRC24M_TEST:
            break;
        case ADC_ASEL_PMU_TEST:
            ch_sel = 0;
            adc_pmu_ch_select(ch);
            break;
        default:
            ASSERT(0, "gpadc channel not support %x", ch);
            break;
        }
    }
    adc_con->adc_mux_sel = adc_mux_sel;
    adc_con->adc_asel = adc_asel;
    adc_con->ch_sel = ch_sel;
}

void adc_internal_signal_to_io(enum AD_CH ch, u16 gpio)
{
    gpio_set_mode(IO_PORT_SPILT(gpio), PORT_HIGHZ);

    adc_sample(ch, 0, 0);

    u32 io_ch = adc_io2ch(gpio);

    u32 ch_sel = ADC_GET_NEXT(io_ch);

    struct gpadc_con_t adc_con;
    adc_con.value = JL_ADC->CON;
    //cppcheck-suppress unreadVariable
    adc_con.adc_mux_sel = ADC_MAIN_TMUX;
    //cppcheck-suppress unreadVariable
    adc_con.ch_sel = ch_sel;
    JL_ADC->CON = adc_con.value;
}

void adc_test_func()
{
    printf("vbg:%d", adc_get_value(AD_CH_PMU_VBG));
    printf("vbg_0:%d", adc_get_value_blocking(AD_CH_PMU_WVBG0));
    printf("vbg_1:%d", adc_get_value_blocking(AD_CH_PMU_MVBG08));
    printf("vbg_2:%d", adc_get_value_blocking(AD_CH_PMU_LVDVBG));
    printf("vbg_3:%d", adc_get_value_blocking(AD_CH_PMU_WVBG1));
    printf("vtemp:%d", adc_get_value_blocking(AD_CH_PMU_VTEMP));
    printf("vbat:%d", adc_get_value_blocking(AD_CH_PMU_VBAT));

    for (int i = 0; i < ARRAY_SIZE(adc_ch_io_table); i++) {
        gpio_set_mode(IO_PORT_SPILT(adc_ch_io_table[i]),  PORT_HIGHZ);
        u32 adc_value = adc_get_value_blocking(adc_io2ch(adc_ch_io_table[i]));
        u32 voltage = adc_get_voltage_blocking(adc_io2ch(adc_ch_io_table[i]));
        printf("ADC%d: %d @ %d(mv)", i, adc_value, voltage);
    }

    adc_internal_signal_to_io(AD_CH_PMU_MVBG08, IO_PORTA_13);
    adc_dump();
}


