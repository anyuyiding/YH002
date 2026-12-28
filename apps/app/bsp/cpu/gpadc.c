#include "gpadc.h"
#include "efuse.h"
#include "jiffies.h"
/* #include "timer.h" */

#define LOG_TAG_CONST       GPADC
#define LOG_TAG             "[GPADC]"
#define LOG_ERROR_ENABLE
#define LOG_DEBUG_ENABLE
#define LOG_INFO_ENABLE
#define LOG_CLI_ENABLE
#include "debug.h"

/*-----------------------------------------------------------
 * 常量与配置
 *-----------------------------------------------------------*/
#define ADC_ENABLE_PREEMPTIVE_MODE  1   // 阻塞式采集使能
#define ADC_SAMPLE_PERIOD_PMU_MS    500 // PMU通道采样周期默认值 单位:ms
#define ADC_QUEUE_MAX_SIZE  8   // 采集队列支持的最大通道数

#define ADC_FILTER_ALPHA      16
#define ADC_FILTER_ALPHA_OLD    ((u32)(ADC_FILTER_ALPHA * 0.5))
#define ADC_FILTER_ALPHA_NEW    (ADC_FILTER_ALPHA - ADC_FILTER_ALPHA_OLD)


/*-----------------------------------------------------------
 * 外部变量
 *-----------------------------------------------------------*/
extern const u8 adc_vbat_ch_en;
extern const u8 adc_vtemp_ch_en;
extern const u8 adc_data_res; //adc 采样精度
extern const u8 gpadc_battery_mode;
extern const u16 gpadc_battery_trim_vddiom_voltage;
extern const u16 gpadc_battery_trim_voltage;

#include "gpadc_battery.c"

/*-----------------------------------------------------------*/
struct adc_channel_t  {
    u32 last_update_time;
    u32 ch;
    union {
        u32 value;
        u32 voltage;
    } v;
    u16 sample_period;
    u8 voltage_mode;
};

/*-----------------------------------------------------------*/

static struct adc_channel_t  adc_queue[ADC_QUEUE_MAX_SIZE + ADC_ENABLE_PREEMPTIVE_MODE];
static u8 cur_ch; // adc采集队列当前编号
static u16 adc_scan_timer_id = 0;

static u8 adc_suspend_status = 1;
static u8 gpadc_lock;


/*-----------------------------------------------------------
 * 工具函数
 *-----------------------------------------------------------*/

static void gpadc_test(void *priv);

#define ADC_FULL_SCALE()    ((1<<adc_data_res)-1)

static u32 is_invalid_ch(u32 ch)
{
    return (ch == (u32) - 1);
}

void adc_channel_dump(u32 code)
{
    printf("ADC Channel: 0x%08X\n", code);
    printf("  main     = 0x%02X\n", ADC_GET_MAIN(code));
    printf("  sub      = 0x%02X\n", ADC_GET_SUB(code));
    printf("  next_main = 0x%02X\n", ADC_GET_NEXT_MAIN(code));
    printf("  next_sub  = 0x%02X\n", ADC_GET_NEXT_SUB(code));
}

/*-----------------------------------------------------------
 * adc 通道 -> 队列索引
 *-----------------------------------------------------------*/
static u32 adc_ch2num(enum AD_CH ch)
{
    for (u32 i = 0; i < ADC_QUEUE_MAX_SIZE; i++) {
        if (adc_queue[i].ch == ch) {
            return i;
        }
    }

    return -1;
}

static u32 adc_get_vbg_voltage()
{
#if ADC_VBG_DATA_WIDTH
    int data = efuse_get_gpadc_vbg_trim();
    int sign = (data >> ADC_VBG_DATA_WIDTH) & 0x01;
    data = data & ((1 << ADC_VBG_DATA_WIDTH) - 1);

    if (sign == 1) {
        return  ADC_VBG_CENTER - data * ADC_VBG_TRIM_STEP;
    } else {
        return  ADC_VBG_CENTER + data * ADC_VBG_TRIM_STEP;
    }

#else
    return ADC_VBG_CENTER;
#endif
}

/*-----------------------------------------------------------
 * 滤波工具
 *-----------------------------------------------------------*/
static u32 adc_filter_update(enum AD_CH ch, u32 adc_value_old, u32 adc_value_new)
{
    adc_value_new *= ADC_FILTER_ALPHA;
    return (adc_value_old * ADC_FILTER_ALPHA_OLD + adc_value_new * ADC_FILTER_ALPHA_NEW) / ADC_FILTER_ALPHA;
}
/*-----------------------------------------------------------
 * 通道管理：添加/删除/设置周期/电压模式
 *-----------------------------------------------------------*/
u32 adc_add_sample_ch(enum AD_CH ch)
{
    for (u32 i = 0; i < ADC_QUEUE_MAX_SIZE; i++) {
        if (adc_queue[i].ch == ch) {
            break;
        } else if (is_invalid_ch(adc_queue[i].ch)) {
            adc_queue[i].ch = ch;
            adc_queue[i].last_update_time = 0;
            adc_queue[i].v.value = (u16) - 1;
            adc_queue[i].sample_period = 0;
            adc_queue[i].voltage_mode = AD_MODE_DEFAULT;
            return i;
        }
    }

    return -1;
}

u32 adc_delete_ch(enum AD_CH ch)
{
    for (u32 i = 0; i < ADC_QUEUE_MAX_SIZE; i++) {
        if (adc_queue[i].ch == ch) {
            adc_queue[i].ch = -1;
            return i;
        }
    }

    return -1;
}

u32 adc_set_sample_period(enum AD_CH ch, u32 ms)
{
    for (u32 i = 0; i < ADC_QUEUE_MAX_SIZE; i++) {
        if (adc_queue[i].ch == ch) {
            adc_queue[i].sample_period = msecs_to_jiffies(ms);
            adc_queue[i].last_update_time = msecs_to_jiffies(ms) + jiffies;
            return i;
        }
    }

    return -1;
}

u32 adc_set_voltage_mode(enum AD_CH ch, enum AD_MODE mode)
{
    u32 num = adc_ch2num(ch);

    if (num == -1) {
        return -1;
    }

    adc_queue[num].voltage_mode = mode;
    return num;
}

/*-----------------------------------------------------------
 * next channel selection
 * 返回：>=0 为索引，否则 -1 表示无可采样通道
 *-----------------------------------------------------------*/
static int adc_next_channel()
{
    if (cur_ch == ADC_QUEUE_MAX_SIZE) {
        cur_ch = 0;
    }

    for (u32 i = cur_ch; i < ADC_QUEUE_MAX_SIZE; i++) {
        if (is_invalid_ch(adc_queue[i].ch)) {
            continue;
        }

        if (adc_queue[i].sample_period) {
            if (time_before(adc_queue[i].last_update_time, jiffies)) {
                adc_queue[i].last_update_time += adc_queue[i].sample_period;
            } else {
                continue;
            }
        }

        return i;
    }

    return ADC_QUEUE_MAX_SIZE;
}
/*-----------------------------------------------------------
 * 基本查询接口
 *-----------------------------------------------------------*/
u32 adc_get_value(enum AD_CH ch)
{
    for (u32 i = 0; i < ADC_QUEUE_MAX_SIZE; i++) {
        if (adc_queue[i].ch == ch) {
            return adc_queue[i].v.value;
        }
    }

    //无法找到ch
    return -1;
}
u32 adc_get_voltage(enum AD_CH ch)
{
    for (int i = 0; i < ADC_QUEUE_MAX_SIZE; i++) {
        if (ch == adc_queue[i].ch && adc_queue[i].voltage_mode == AD_MODE_VOLTAGE) {
            return adc_queue[i].v.voltage / ADC_FILTER_ALPHA;
        }
    }

    u32 adc_vbg = adc_get_value(AD_CH_PMU_VBG);
    u32 adc_value;

    if (ch == AD_CH_IOVDD) {
        adc_value = (0XFFFF >> (16 - adc_data_res));
    } else {
        adc_value = adc_get_value(ch);
    }

    return adc_value_to_voltage(adc_vbg, adc_value);
}

/*-----------------------------------------------------------
 * adc 值 -> 电压转换
 *-----------------------------------------------------------*/
u32 adc_value_to_voltage(u32 adc_vbg, u32 adc_value)
{
    u32 tmp = adc_get_vbg_voltage();

    if (adc_vbg == 0) {
        log_error("func:%s(), line:%d, adc_vbg = 0\n", __func__, __LINE__);
        adc_vbg  = adc_get_vbg_voltage() / 3300 * ADC_FULL_SCALE();
    }

    u32 adc_voltage = adc_value * tmp / adc_vbg;
    return adc_voltage;
}
static bool adc_wait_blocking_done(void)
{
    const u32 timeout_us = 10000;
    for (u32 i = 0; i < timeout_us; i++) {
        if (is_invalid_ch(adc_queue[ADC_QUEUE_MAX_SIZE].ch)) {
            return true;
        }
        udelay(1);
    }
    log_error("ADC blocking timeout\n");
    return false;
}

u32 adc_get_value_blocking(enum AD_CH ch)
{
    if (ch == AD_CH_IOVDD) {
        adc_queue[ADC_QUEUE_MAX_SIZE].v.value = ADC_FULL_SCALE();
        return adc_queue[ADC_QUEUE_MAX_SIZE].v.value;
    }

    adc_wait_blocking_done();
    gpadc_spin_lock(&gpadc_lock);
    adc_queue[ADC_QUEUE_MAX_SIZE].ch = ch;
    gpadc_spin_unlock(&gpadc_lock);

    adc_wait_enter_idle();

    local_irq_disable();

    adc_sample(adc_queue[ADC_QUEUE_MAX_SIZE].ch, 0, 1);

    adc_queue[ADC_QUEUE_MAX_SIZE].v.value = adc_wait_pnd();

    adc_set_enter_idle();

    local_irq_enable();

    adc_queue[ADC_QUEUE_MAX_SIZE].ch = -1;

    return adc_queue[ADC_QUEUE_MAX_SIZE].v.value;
}

u32 adc_get_value_blocking_filter_dma(enum AD_CH ch, u32 *buffer, u32 sample_times)
{
    if (ch == AD_CH_IOVDD) {
        adc_queue[ADC_QUEUE_MAX_SIZE].v.value = ADC_FULL_SCALE();
        return adc_queue[ADC_QUEUE_MAX_SIZE].v.value;
    }

    adc_wait_blocking_done();
    gpadc_spin_lock(&gpadc_lock);
    adc_queue[ADC_QUEUE_MAX_SIZE].ch = ch;
    gpadc_spin_unlock(&gpadc_lock);

    adc_wait_enter_idle();

    local_irq_disable();

    adc_sample(adc_queue[ADC_QUEUE_MAX_SIZE].ch, 0, 1);

    u32 min_value = (u32) - 1;
    u32 max_value = 0;
    u32 sum_value = 0;

    for (u32 i = 0; i < sample_times; i++) {
        u32 v = adc_wait_pnd();

        if (v > max_value) {
            max_value = v;
        }

        if (v < min_value) {
            min_value = v;
        }

        sum_value += v;

        if (buffer) {
            buffer[i] = v;
        }
    }

    sum_value -= max_value;
    sum_value -= min_value;

    adc_queue[ADC_QUEUE_MAX_SIZE].v.value = sum_value;

    adc_set_enter_idle();

    local_irq_enable();

    adc_queue[ADC_QUEUE_MAX_SIZE].ch = -1;

    return adc_queue[ADC_QUEUE_MAX_SIZE].v.value;
}
u32 adc_get_value_blocking_filter(enum AD_CH ch, u32 sample_times)
{
    u32 ch_adc_value = 0;
    u32 ch_min_value = (u32) - 1;
    u32 ch_max_value = 0;

    if (sample_times <= 2) {
        sample_times = 3;
    }

    if (ch == AD_CH_IOVDD) {
        ch_adc_value = ADC_FULL_SCALE();
        return ch_adc_value;
    }

    for (int i = 0; i < sample_times; i++) {

        u32 adc_value = adc_get_value_blocking(ch);

        if (adc_value > ch_max_value) {
            ch_max_value = adc_value;
        }

        if (adc_value < ch_min_value) {
            ch_min_value = adc_value;
        }

        ch_adc_value += adc_value;
    }

    ch_adc_value -= ch_max_value;
    ch_adc_value -= ch_min_value;

    ch_adc_value /= sample_times - 2;

    return ch_adc_value;
}
u32 adc_get_voltage_blocking(enum AD_CH ch)
{
    u32 vbg_adc_value = adc_get_value_blocking(AD_CH_LDOREF);
    u32 ch_adc_value = adc_get_value_blocking(ch);
    return adc_value_to_voltage(vbg_adc_value, ch_adc_value);
}
u32 adc_get_voltage_blocking_filter(enum AD_CH ch, u32 sample_times)
{
    if (sample_times <= 2) {
        sample_times = 3;
    }

    u32 min_value = (u32) - 1;
    u32 max_value = 0;
    u32 sum_value = 0;

    for (int i = 0; i < sample_times; i++) {

        u32 v = adc_get_voltage_blocking(ch);

        if (v > max_value) {
            max_value = v;
        }

        if (v < min_value) {
            min_value = v;
        }

        sum_value += v;

    }

    sum_value -= max_value;
    sum_value -= min_value;

    sum_value /= sample_times - 2;
    return sum_value;
}
/*-----------------------------------------------------------
 * CPU 模式下的 ADC 处理（中断中调用）
 *-----------------------------------------------------------*/
static u32 adc_cpu_mode_process(u32 adc_value)
{
    if (adc_queue[cur_ch].ch == AD_CH_PMU_VBAT) {
        battery_filter_update(adc_value);

        if (AD_CH_PMU_VBAT == AD_CH_IOVDD) {
            adc_value = ADC_FULL_SCALE();
        }
    }

    if (adc_queue[cur_ch].voltage_mode == AD_MODE_VOLTAGE) {
        u32 vbg_value = adc_queue[0].v.value;
        u32 voltage = adc_value_to_voltage(vbg_value, adc_value);
        adc_queue[cur_ch].v.voltage = adc_filter_update(adc_queue[cur_ch].ch, adc_queue[cur_ch].v.voltage, voltage);
        /* printf("%d ad[%x]: %d %d", cur_ch, adc_queue[cur_ch].ch, adc_value, adc_queue[cur_ch].v.voltage); */
    } else if (adc_queue[cur_ch].ch == AD_CH_LDOREF) {
        /* adc_queue[0].v.value = adc_filter_update(AD_CH_LDOREF, adc_queue[0].v.value, adc_value); */
        if (adc_value == 0) {
            log_error("adc_cpu_mode_process vbg = 0\n");
        } else {
            adc_queue[0].v.value = adc_value;
        }
    } else {
        adc_queue[cur_ch].v.value = adc_value;
    }

    /* printf("%d ad[%x]: %d %d", cur_ch, adc_queue[cur_ch].ch, adc_value, adc_queue[cur_ch].v.voltage); */
    if (!is_invalid_ch(adc_queue[ADC_QUEUE_MAX_SIZE].ch)) {
        adc_close();
        return 1;
    }

    return 0;
}
___interrupt
static void adc_irq()
{
    if (!is_invalid_ch(adc_queue[ADC_QUEUE_MAX_SIZE].ch)) {
        adc_close();
        return;
    }

    u32 adc_value = adc_get_res();

    if (adc_value == (u32) - 1) {
        return;
    }

    if (adc_cpu_mode_process(adc_value)) {
        return;
    }

    cur_ch++;

    if (cur_ch == ADC_QUEUE_MAX_SIZE) {
        adc_close();
        return;
    }

    cur_ch = adc_next_channel();

    if (cur_ch == ADC_QUEUE_MAX_SIZE) {
        adc_close();
    } else {
        if (adc_queue[cur_ch].ch == AD_CH_IOVDD) {
            adc_sample(AD_CH_LDOREF, 1, 0);
        } else {
            adc_sample(adc_queue[cur_ch].ch, 1, 0);
        }
    }
}
/*-----------------------------------------------------------
 * 定时触发adc队列采样（中断中调用）
 *-----------------------------------------------------------*/
void adc_scan(void *priv)
{
    if (adc_suspend_status == 1) {
        return;
    }

    gpadc_spin_lock(&gpadc_lock);

    if (!is_invalid_ch(adc_queue[ADC_QUEUE_MAX_SIZE].ch)) {
        gpadc_spin_unlock(&gpadc_lock);
        return;
    }

    if (adc_idle_query()) {
        gpadc_spin_unlock(&gpadc_lock);

        return;
    }

    cur_ch = adc_next_channel();

    if (cur_ch == ADC_QUEUE_MAX_SIZE) {
        gpadc_spin_unlock(&gpadc_lock);
        return;
    }

    adc_sample(adc_queue[cur_ch].ch, 1, 1);

    gpadc_spin_unlock(&gpadc_lock);
}

static void adc_hw_init(void)
{
    adc_suspend();
    adc_data_res_check();
    adc_register_clear();
    adc_pmu_vbg_enable();

    memset(adc_queue, 0xff, sizeof(adc_queue));
    adc_adjust_div();

    /* LDOREF */
    adc_add_sample_ch(AD_CH_LDOREF);
    adc_set_voltage_mode(AD_CH_LDOREF, AD_MODE_DEFAULT);

    if (adc_vbat_ch_en || adc_vtemp_ch_en) {
        adc_set_sample_period(AD_CH_LDOREF, ADC_SAMPLE_PERIOD_PMU_MS);
    } else {
        adc_set_sample_period(AD_CH_LDOREF, -1);
    }

    /* PMU VBAT */
    adc_add_sample_ch(AD_CH_PMU_VBAT);
    adc_set_voltage_mode(AD_CH_PMU_VBAT, AD_MODE_VOLTAGE);

    if (adc_vbat_ch_en) {
        adc_set_sample_period(AD_CH_PMU_VBAT, ADC_SAMPLE_PERIOD_PMU_MS);
    } else {
        adc_set_sample_period(AD_CH_PMU_VBAT, -1);
    }

    /* PMU VTEMP */
    adc_add_sample_ch(AD_CH_PMU_VTEMP);
    adc_set_voltage_mode(AD_CH_PMU_VTEMP, AD_MODE_VOLTAGE);

    if (adc_vtemp_ch_en) {
        adc_set_sample_period(AD_CH_PMU_VTEMP, ADC_SAMPLE_PERIOD_PMU_MS);
    } else {
        adc_set_sample_period(AD_CH_PMU_VTEMP, -1);
    }

    adc_queue[0].v.value = adc_get_value_blocking_filter(AD_CH_LDOREF, 16);
    printf("LDOREF = %d\n", adc_get_value(AD_CH_LDOREF));

    adc_queue[1].v.voltage = adc_get_voltage_blocking(AD_CH_PMU_VBAT) * ADC_FILTER_ALPHA;
    printf("vbat = %d mv\n", adc_get_voltage(AD_CH_PMU_VBAT)*AD_CH_PMU_VBAT_DIV);

    adc_queue[2].v.voltage = adc_get_voltage_blocking(AD_CH_PMU_VTEMP) * ADC_FILTER_ALPHA;
    printf("vtemp = %d mv\n", adc_get_voltage(AD_CH_PMU_VTEMP));

    gpadc_battery_init();

    adc_resume();
}

void adc_suspend()
{
    if (adc_suspend_status == 0) {
        unrequest_irq(IRQ_GPADC_IDX);
        adc_suspend_status = 1;
    }

    adc_close();
}

void adc_resume()
{
    if (adc_suspend_status == 1) {
        request_irq(IRQ_GPADC_IDX, 3, adc_irq, 0);//注册中断函数
        adc_suspend_status = 0;
    }
}

LP_RUNCODE_AT(.lp_running.bsp.text)
u8 adc_is_suspend(void)
{
    return adc_suspend_status;
}

void adc_refresh()
{
    for (u8 ch = 0; ch < ADC_QUEUE_MAX_SIZE; ch++) {
        if (adc_queue[ch].voltage_mode == AD_MODE_VOLTAGE) {
            u32 voltage = adc_get_voltage_blocking(adc_queue[ch].ch) * ADC_FILTER_ALPHA;
            adc_queue[ch].v.voltage = voltage;
            log_info("ch:%d, voltage:%dmv\n", ch, voltage);
        } else if (adc_queue[ch].ch == AD_CH_LDOREF) {
            u32 adc_value = adc_get_value_blocking_filter(AD_CH_LDOREF, 12);
            adc_queue[0].v.value = adc_value;
            log_info("LDOREF = %d\n", adc_value);
        } else {
            u32 adc_value = adc_get_value_blocking_filter(AD_CH_LDOREF, 3);
            adc_queue[ch].v.value = adc_value;
            log_info("ch:%d, value:%d\n", ch, adc_value);
        }
    }
}

void adc_update_vbg_value_restart(u8 cur_miovdd_level, u8 new_miovdd_level)
{
    //该接口有bug, 需提供“获取x档位对应的iovdd电压” 的接口
    log_info("cur = %d, new = %d\n", cur_miovdd_level, new_miovdd_level);
    u32 cur_miovdd_vol = 2100 + cur_miovdd_level * 100;
    u32 new_miovdd_vol = 2100 + new_miovdd_level * 100;
    adc_queue[0].v.value = adc_queue[0].v.value * cur_miovdd_vol / new_miovdd_vol;
}

u32 adc_check_vbat_lowpower()
{
    return 0;
}

#include "sys_timer.h"
void adc_init(void)
{
    adc_close();
    adc_hw_init();
    /* gpadc_test(NULL); */
}

static u8 gpadc_idle_query(void)
{
    if (adc_idle_query()) {
        return 0; //不可以进入休眠
    }

    return 1; //可以进入休眠
}

REGISTER_LP_TARGET(gpadc_lp_target) = {
    .name = "gpadc",
    .is_idle = gpadc_idle_query,
};

static void gpadc_test(void *priv)
{
    extern void adc_test_func();
    adc_test_func();
    printf("ad_pa1:%d", adc_get_value(AD_CH_IO_PA1));
    printf("vbat_value:%d\n", adc_get_value_blocking(AD_CH_PMU_VBAT)*AD_CH_PMU_VBAT_DIV);
    printf("vbat:%dmv\n", adc_get_voltage(AD_CH_PMU_VBAT)*AD_CH_PMU_VBAT_DIV);
    printf("vbat:%dmv\n", adc_get_voltage_blocking(AD_CH_PMU_VBAT)*AD_CH_PMU_VBAT_DIV);
    printf("battery:%dmv\n", gpadc_battery_get_voltage());
}



/*-----------------------------------------------------------
 * 后续移动到其他文件
 *-----------------------------------------------------------*/
_WEAK_
u16 efuse_get_vtemp(void)
{
    return 0;
}

s32 gpadc_get_ntc_temperature()
{
    const u8 Vbit = 3;//mv
    const u16 Vcent = 1440;//mv
    const float Factor = -3.57f;//mv/°C

    const u8 efuse_dtemp_vol_record = efuse_get_vtemp();

    const u8 E_t25 = efuse_dtemp_vol_record;
    const u8 E_offset = E_t25 & 0x3f;
    const u8 E_sig = E_t25 & BIT(6);
    const u32 V_offset = E_offset * Vbit;
    const s32 V_t25 = E_sig ? (Vcent - V_offset) : (Vcent + V_offset);

    const u32 V_tnow = adc_get_voltage(AD_CH_PMU_VTEMP);

    const s32 Tnow = 25 - (((s32)V_t25 - (s32)V_tnow) / Factor);

    return Tnow;
}

