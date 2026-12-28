#include "gpadc_hw.h"
#include "gpadc.h"

#define LOG_TAG_CONST       GPADC
#define LOG_TAG             "[GPADC]"
#define LOG_ERROR_ENABLE
#define LOG_DEBUG_ENABLE
#define LOG_INFO_ENABLE
#define LOG_CLI_ENABLE
#include "debug.h"
const u8 adc_data_res = 10; //adc 采样精度
const static u8 adc_data_res_table[1] = {10}; //采样精度
void adc_data_res_check()
{
    for (u32 i = 0; i < ARRAY_SIZE(adc_data_res_table); i++) {
        if (adc_data_res_table[i] == adc_data_res) {
            return;
        }
    }
    ASSERT(0, "adc_data_res = %d set error", adc_data_res);
}
static void adc_wait_idle_timeout()
{
    u32 time_out_us = 1000;
    while (time_out_us--) {
        asm("csync");
        if (GPADC_CON->adc_en == 0) {
            return;
        }
        udelay(1);
    }
}
void adc_wait_enter_idle() //等待adc进入空闲状态，才可进行阻塞式采集
{
    if (GPADC_CON->adc_en) {
        adc_wait_idle_timeout();
        adc_close();
    }
}
static u32 adc_wait_pnd_timeout()
{
    u32 time_out_us = 1000;
    while (time_out_us--) {
        asm("csync");
        if (GPADC_CON->done_pnd) {
            return 1; //成功检测到pnd
        }
        udelay(1);
    }
    ASSERT(0, "adc timeout %x", JL_ADC->CON);
    return 0; //失败
}
u32 adc_wait_pnd()   //cpu采集等待pnd
{
    u32 adc_res;
    if (adc_wait_pnd_timeout()) {
        adc_res = JL_ADC->RES; //默认右对齐
    } else {
        adc_res = 0;
    }
    GPADC_CON->cpnd = 1; //clr pnd & kistart
    return adc_res;
}
void adc_set_enter_idle()
{
    adc_close();
}
void adc_sample(enum AD_CH ch, u32 ie, u32 calibrate_en) //启动一次cpu模式的adc采样
{
    struct gpadc_con_t adc_con;
    adc_con.adc_baud = adc_get_clk_div();
    adc_con.wait_time = 1;
    adc_con.adc_en = 1;
    adc_con.adc_ae = 1;
    adc_con.adc_clken = 1;
    adc_con.cpnd = 1;   //kistart
    adc_con.done_pnd_clr = 1;
    if (ie) {
        adc_con.done_pnd_ie = 1;
    }
    adc_ana_ch_sel(ch, &adc_con);

    JL_ADC->CON = adc_con.value;

    u32 adc_mux_sel = ADC_GET_MAIN(ch);
    u32 adc_asel = ADC_GET_SUB(ch);
    u32 ch_sel = ADC_GET_NEXT(ch);

    /* printf("ch: %x[%x-%x-%x] ADC_CON: %x", ch, adc_mux_sel, adc_asel, ch_sel, JL_ADC->CON); */
}
void adc_close()
{
    GPADC_CON->value = 0;
    GPADC_CON->adc_clken = 1;
    GPADC_CON->done_pnd_clr = 1;
    GPADC_CON->cpnd = 1;
    GPADC_CON->value = 0;
    ADC_PMU_CH_CLOSE();
}
void adc_dump(void)
{
    struct gpadc_con_t reg;
    reg.value = JL_ADC->CON;
    printf("=== GPADC_CON Register Dump ===");
    printf("RAW VALUE      : 0x%08X", reg.value);
    printf("ADC_RES:0x%x", JL_ADC->RES);
    printf("--------------------------------");
    printf("DONE_PND       : %u", reg.done_pnd);
    printf("DONE_PND_CLR   : %u", reg.done_pnd_clr);
    printf("DONE_PND_IE    : %u", reg.done_pnd_ie);
    printf("ADC_ASEL       : 0x%X", reg.adc_asel);
    printf("ADC_MUX_SEL    : 0x%X", reg.adc_mux_sel);
    printf("ADC_ITRIM_EN   : %u", reg.adc_itrim_en);
    printf("ADC_CLKEN      : %u", reg.adc_clken);
    printf("ADC_ISEL       : %u", reg.adc_isel);
    printf("WAIT_TIME      : 0x%X (%u cycles)", reg.wait_time, 8 * reg.wait_time);
    printf("CH_SEL         : 0x%X", reg.ch_sel);
    printf("PND            : %u", reg.pnd);
    printf("CPND           : %u", reg.cpnd);
    printf("ADC_IE         : %u", reg.adc_ie);
    printf("ADC_EN         : %u", reg.adc_en);
    printf("ADC_AE         : %u", reg.adc_ae);
    printf("ADC_BAUD       : %u", reg.adc_baud);
    printf("================================");
}
u32 adc_get_res()
{
    if (GPADC_CON->done_pnd) {
        return JL_ADC->RES;
    }
    return -1;
}
u32 adc_idle_query()
{
    return GPADC_CON->adc_en;
}
void adc_register_clear()
{
    JL_ADC->CON = 0;
}
