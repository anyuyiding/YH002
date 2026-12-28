#include "app_config.h"
#include "pwm_led.h"
#include "asm/power_interface.h"



void pwm_led_clk_init(void)
{
}

void pwm_led_clk_close(void)
{
}

extern u32 get_strc_hz();
u32 pwm_led_clk_freq(void)
{
    return get_strc_hz();
}

