#include "gpadc.h"
#include "efuse.h"
#include "jiffies.h"
#include "stdlib.h"

#define LOG_TAG_CONST       GPADC
#define LOG_TAG             "[GPADC]"
#define LOG_ERROR_ENABLE
#define LOG_DEBUG_ENABLE
#define LOG_INFO_ENABLE
#define LOG_CLI_ENABLE
#include "debug.h"

#define BATTERY_VOLTAGE_BUF_SIZE   20
#define BATTERY_DATA_BUF_MID       10
#define BATTERY_VALUE_BUF_SIZE     8

static u32 battery_voltage_buf[BATTERY_VOLTAGE_BUF_SIZE];
static u32 battery_value_buf[BATTERY_VALUE_BUF_SIZE];

static struct battery_filter_t  {
    u32 filtered_voltage;
    u8 voltage_idx;
    u8 value_idx;
    u32 *voltage_buf;
    u32 *value_buf;
    u32 sum_value;
} battery_fifo;

_WEAK_
u32 get_vddiom_voltage()
{
    return get_vddiom_vol();
}

_WEAK_
u32 efuse_get_vbat_3700()
{
    u32 vddiom_vol = gpadc_battery_trim_vddiom_voltage;
    u32 adc_value_max = BIT(adc_data_res) - 1;
    u32 voltage = gpadc_battery_trim_voltage / AD_CH_PMU_VBAT_DIV;

    return 8 * voltage * adc_value_max / vddiom_vol;
}
/*-----------------------------------------------------------
 * 电池模块实现
 * - 使用 qsort 替换插入排序以提高效率
 * - 保留原均值滤波/加权逻辑
 *-----------------------------------------------------------*/
static int cmp_u32(const void *a, const void *b)
{
    u32 va = *(const u32 *)a;
    u32 vb = *(const u32 *)b;

    if (va < vb) {
        return -1;
    }

    if (va > vb) {
        return 1;
    }

    return 0;
}

static inline void sort_ascending(u32 arr[], u32 n)
{
    qsort(arr, n, sizeof(u32), cmp_u32);
}

static u32 gpadc_battery_get_average(u32 *data, u32 size, u32 mid)
{
    u32 sum_v = 0;
    u32 start = (size - mid) / 2;
    u32 end = start + mid;

    for (u32 i = start; i < end; i++) {
        sum_v += data[i];
    }

    return sum_v / mid;
}

static u32 gpadc_battery_value_to_voltage(u32 value)
{
    int sum_v = 0;

    if (value == 0) {
        for (u8 i = 0; i < BATTERY_VALUE_BUF_SIZE; i++) {
            battery_fifo.value_buf[i] = adc_get_value_blocking(AD_CH_PMU_VBAT);
            sum_v += battery_fifo.value_buf[i];
        }
    } else {
        u32 *p = &battery_fifo.value_buf[battery_fifo.value_idx];
        sum_v = battery_fifo.sum_value + value - *p;
        *p = value;
        battery_fifo.value_idx++;

        if (battery_fifo.value_idx >= BATTERY_VALUE_BUF_SIZE) {
            battery_fifo.value_idx = 0;
        }
    }

    battery_fifo.sum_value = sum_v;

    int K = efuse_get_vbat_3700();
    int Dg = get_vddiom_voltage() - gpadc_battery_trim_vddiom_voltage;
    int V;

    if (K == 0) {
        V = adc_value_to_voltage(adc_get_value(AD_CH_PMU_VBG), sum_v);
        V = V * AD_CH_PMU_VBAT_DIV / BATTERY_VALUE_BUF_SIZE;
    } else {
        V = gpadc_battery_trim_voltage * sum_v / K + (Dg * sum_v / (BIT(adc_data_res) * (8 / AD_CH_PMU_VBAT_DIV)));
    }

    return (u32)V;
}

int gpadc_battery_init()
{
    if (gpadc_battery_mode != MEAN_FILTERING_MODE) {
        return 0;
    }

    log_info("func:%s(), line:%d\n", __func__, __LINE__);

    memset(battery_voltage_buf, 0, sizeof(battery_voltage_buf));
    battery_fifo.filtered_voltage = 0;
    battery_fifo.sum_value = 0;
    battery_fifo.voltage_buf = battery_voltage_buf;
    battery_fifo.voltage_idx = 0;
    battery_fifo.value_buf = battery_value_buf;
    battery_fifo.value_idx = 0;

    for (u8 i = 0; i < BATTERY_VOLTAGE_BUF_SIZE; i++) {
        battery_fifo.voltage_buf[i] = gpadc_battery_value_to_voltage(0);
        log_info("gpadc_battery_init voltage_buf[%d]:%dmv\n", i, battery_fifo.voltage_buf[i]);
    }

    sort_ascending(battery_fifo.voltage_buf, BATTERY_VOLTAGE_BUF_SIZE);
    battery_fifo.filtered_voltage = gpadc_battery_get_average(battery_fifo.voltage_buf, BATTERY_VOLTAGE_BUF_SIZE, BATTERY_DATA_BUF_MID);
    log_info("gpadc_battery_init voltage:%dmv\n", battery_fifo.filtered_voltage);

    return 0;
}

static u32 battery_filter_update(u32 value)
{
    if (gpadc_battery_mode == MEAN_FILTERING_MODE) {
        u32 voltage = gpadc_battery_value_to_voltage(value);
        battery_fifo.voltage_buf[battery_fifo.voltage_idx] = voltage;
        battery_fifo.voltage_idx++;

        if (battery_fifo.voltage_idx >= BATTERY_VOLTAGE_BUF_SIZE) {
            battery_fifo.voltage_idx = 0;
        }

        u32 buffer[BATTERY_VOLTAGE_BUF_SIZE];
        memcpy(buffer, battery_fifo.voltage_buf, sizeof(buffer));
        sort_ascending(buffer, BATTERY_VOLTAGE_BUF_SIZE);
        battery_fifo.filtered_voltage = gpadc_battery_get_average(buffer, BATTERY_VOLTAGE_BUF_SIZE, BATTERY_DATA_BUF_MID);
    }

    return 0;
}

u32 gpadc_battery_get_voltage()
{
    if (gpadc_battery_mode == MEAN_FILTERING_MODE) {
        return battery_fifo.filtered_voltage;
    } else if (gpadc_battery_mode == WEIGHTING_MODE) {
        return adc_get_voltage(AD_CH_PMU_VBAT) * AD_CH_PMU_VBAT_DIV;
    } else {
        return 0;
    }
}

void gpadc_battery_refresh()
{
    if (gpadc_battery_mode == MEAN_FILTERING_MODE) {
        for (u8 i = 0; i < BATTERY_VOLTAGE_BUF_SIZE; i++) {
            battery_fifo.voltage_buf[i] = gpadc_battery_value_to_voltage(0);
            printf("i:%d, %d\n", i, battery_fifo.voltage_buf[i]);
        }
    } else if (gpadc_battery_mode == WEIGHTING_MODE) {
        adc_refresh();
    }
}


