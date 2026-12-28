#ifndef  __GPADC_V11_H__
#define  __GPADC_V11_H__

#include "typedef.h"
#include "gpadc_def.h"

struct gpadc_con_t {
    union {
        struct {
            u32 adc_baud: 3;
            u32 adc_ae: 1;
            u32 adc_en: 1;
            u32 adc_ie: 1;
            u32 cpnd: 1;
            u32 pnd: 1;
            u32 ch_sel: 4;
            u32 wait_time: 4;
            u32 adc_isel: 1;
            u32 adc_clken: 1;
            u32 adc_itrim_en: 1;
            u32 rev_1: 2;
            u32 adc_mux_sel: 3;
            u32 adc_asel: 4;
            u32 rev_0: 1;
            u32 done_pnd_ie: 1;
            u32 done_pnd_clr: 1;
            u32 done_pnd: 1;
        };
        u32 value;
    };
};

#define     GPADC_CON   ((volatile struct gpadc_con_t *)(&JL_ADC->CON))

#endif


