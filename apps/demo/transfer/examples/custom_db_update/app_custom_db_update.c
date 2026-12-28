#include <stdlib.h>
#include "cpu_debug.h"
#include "msg.h"
#include "includes.h"
#include "app_config.h"
#include "app_action.h"
#include "app_power_mg.h"
#include "clock.h"
#include "sys_timer.h"
#include "gpio.h"
#include "user_cfg.h"
#include "my_malloc.h"
#include "app_comm_proc.h"
#include "common_uart_control.h"
#include "dual_update_demo.h"

#if (CONFIG_APP_CUSTOM_DB_UPDATE)
#define LOG_TAG_CONST       CUSTOM_UPDATE
#define LOG_TAG             "[CUSTOM_UPDATE]"
#define LOG_ERROR_ENABLE
#define LOG_DEBUG_ENABLE
#define LOG_INFO_ENABLE
/* #define LOG_DUMP_ENABLE */
#define LOG_CLI_ENABLE
#include "debug.h"

#if TCFG_USER_BLE_ENABLE
//默认应用不需要打开蓝牙配置,有需要自己添加
#error "confirm, ble need disable !!!!!!"
#endif

#define  DEBUG_TIMER_INFO    0

static u8 custom_update_is_active = 0;

static void custom_update_set_soft_poweroff(void)
{
    log_info("set_soft_poweroff\n");
    app_power_set_soft_poweroff(NULL);
}

static void custom_update_key_event_handler(struct sys_event *event)
{
    log_info("custom_update_key_evnet: %d,%d\n", event->u.key.event, event->u.key.value);

    uint8_t key_type = event->u.key.event;
    uint8_t key_value = event->u.key.value;

    if (key_type == KEY_EVENT_TRIPLE_CLICK
        && (key_value == TCFG_ADKEY_VALUE3 || key_value == TCFG_ADKEY_VALUE0)) {
        custom_update_set_soft_poweroff();
        return;
    }
}

static void custom_update_timer_handle_test(void)
{
#if DEBUG_TIMER_INFO
    log_info("timer 2s");
#endif
}

static void custom_update_app_start()
{

    log_info("=======================================");
    log_info("---------custom db update---------");
    log_info("=======================================");
    log_info("app_file: %s", __FILE__);

    clk_set("sys", TCFG_CLOCK_SYS_HZ);
    clk_set("lsb", TCFG_CLOCK_LSB_HZ);
    clk_set("sfc", TCFG_CLOCK_SFC_HZ);

    // 配置一个通用串口做数据传输
#if TCFG_COMMON_UART_ENABLE
    common_uart_init(TCFG_COMMON_UART_BAUDRATE, COMMON_UART_TX_PIN, COMMON_UART_RX_PIN);
#endif

#if DEBUG_TIMER_INFO
    sys_timer_add(NULL, (void *)custom_update_timer_handle_test, 2000);
#endif

    int msg[4] = {0};
    while (1) {
        get_msg(sizeof(msg) / sizeof(int), msg);
        app_comm_process_handler(msg);
    }

}

static int custom_update_event_handler(struct application *app, struct sys_event *event)
{
    switch (event->type) {
    case SYS_KEY_EVENT:
        custom_update_key_event_handler(event);
        return 0;
    case SYS_BT_EVENT:
        return 0;
    case SYS_DEVICE_EVENT:
        if ((u32)event->arg == DEVICE_EVENT_FROM_DUAL_UPDATE_UART) {
            log_debug("dual_update revice data[%d]:", event->u.dev.value);
            log_debug_hexdump(db_update_packet, event->u.dev.value);
            dual_ota_app_data_deal(0, db_update_packet, event->u.dev.value);
        }
        return 0;
    default:
        return false;
    }
}


static int custom_update_state_machine(struct application *app, enum app_state state,
                                       struct intent *it)
{
    switch (state) {
    case APP_STA_CREATE:
        break;
    case APP_STA_START:
        if (!it) {
            break;
        }
        switch (it->action) {
        case ACTION_CUSTOM_UPDATE_MAIN:
            log_info("ACTION_CUSTOM_UPDATE");
            custom_update_app_start();
            break;
        }
        break;
    case APP_STA_PAUSE:
        break;
    case APP_STA_RESUME:
        break;
    case APP_STA_STOP:
        break;
    case APP_STA_DESTROY:
        log_info("APP_STA_DESTROY\n");
        break;
    }

    return 0;
}

//system check go sleep is ok
LP_RUNCODE_AT(.lp_running.query.text)
static uint8_t custom_update_state_idle_query(void)
{
    return !custom_update_is_active;
}

REGISTER_LP_TARGET(custom_update_lp_target) = {
    .name = "custom_update_state_deal",
    .is_idle = custom_update_state_idle_query,
};

static const struct application_operation app_custom_update_ops = {
    .state_machine  = custom_update_state_machine,
    .event_handler 	= custom_update_event_handler,
};

REGISTER_APPLICATION(app_custom_update) = {
    .name 	= "custom_update",
    .action	= ACTION_CUSTOM_UPDATE_MAIN,
    .ops 	= &app_custom_update_ops,
    .state  = APP_STA_DESTROY,
};

#endif

