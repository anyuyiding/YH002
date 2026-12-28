#include "asm/power_interface.h"
#include "gpio.h"
#include "app_config.h"

//-----------------------------------------------------------------------------------------------------------------------
/* power_param
 */
struct _power_param power_param = {
    .config         = TCFG_LOWPOWER_LOWPOWER_SEL,
    .btosc_hz       = TCFG_CLOCK_OSC_HZ,
    .vddiom_lev     = TCFG_LOWPOWER_VDDIOM_LEVEL,
    .vddiow_lev     = TCFG_LOWPOWER_VDDIOW_LEVEL,
    .osc_type       = TCFG_LOWPOWER_OSC_TYPE,
    .lptmr_flow     = !(TCFG_LOWPOWER_RAM_CODE_EN), //使能配置: 0: 底层控制  1: 外部控制
    .t2             = TCFG_LOWPOWER_IN_TIME_T2,
    .t4             = TCFG_LOWPOWER_OUT_TIME_T4,
    .t_bt_sys       = TCFG_LOWPOWER_TIME_BT_SYS,
};

//----------------------------------------------------------------------------------------------------------------------
/* power_pdata
 */
struct _power_pdata power_pdata = {
    .power_param_p  = &power_param,
};

//----------------------------------------------------------------------------------------------------------------------
void charge_wakeup_init();
void key_wakeup_init();

static const char *power_support_type[] = {"IOVDD", "VPWR"};

void board_power_init()
{
    //gpio_config_init();

    printf("power_supply:%s, lowper_mode:%d", power_support_type[TCFG_POWER_SUPPLY_MODE], TCFG_LOWPOWER_LOWPOWER_SEL);

    power_control(PCONTROL_POWER_SUPPLY, TCFG_POWER_SUPPLY_MODE);
    power_control(PCONTROL_PD_VDDIO_KEEP, VDDIO_KEEP_TYPE_NORMAL);
    power_control(PCONTROL_SF_VDDIO_KEEP, VDDIO_KEEP_TYPE_NORMAL);
    //power_control(PCONTROL_SF_KEEP_LRC, 1);

    power_init(&power_pdata);

#if (!TCFG_CHARGE_ENABLE)
    //power_set_mode(TCFG_LOWPOWER_POWER_SEL);
#endif

    key_wakeup_init();

#if 0
    struct _p33_io_wakeup_config port = {
        .gpio = IO_PORTA_03,
        .pullup_down_mode = PORT_INPUT_PULLUP_10K,
        .edge = FALLING_EDGE,
    };

    p33_io_wakeup_port_init(&port);
    p33_io_wakeup_enable(IO_PORTA_03, 1);
#endif
}
