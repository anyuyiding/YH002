/*********************************************************************************************
    *   Filename        : ble_google_fhn.c

    *   Description     :

    *   Author          :

    *   Email           : zh-jieli.com

    *   Last modifiled  : 2026

    *   Copyright:(c)JIELI  2023-2035  @ , All Rights Reserved.
*********************************************************************************************/
#include "msg.h"
#include "includes.h"
#include "app_config.h"
#include "app_action.h"
#include "btcontroller_config.h"
#include "bt_controller_include/btctrler_task.h"
#include "bt_include/avctp_user.h"
#include "bt_include/btstack_task.h"
#include "app_power_mg.h"
#include "app_comm_bt.h"
#include "sys_timer.h"
#include "gpio.h"
#include <stdlib.h>
#include "app_modules.h"
#include "ble_google_fhn.h"
#include "ble_google_fhn_profile.h"
#include "led_control.h"
#include "common_uart_control.h"
#include "user_cfg.h"
#if RCSP_BTMATE_EN
#include "custom_cfg.h"
#include "rcsp_bluetooth.h"
#include "JL_rcsp_api.h"
#include "code_v2/update_loader_download.h"
#endif
#include "app_ble_spp_api.h"
#include "gfps_platform_api.h"
#include "app_protocol_event.h"

#if (CONFIG_APP_GOOGLE_FHN)  || (CONFIG_APP_FMY_FHN_DUAL)

#define LOG_TAG_CONST       GOOGLE_FHN
#define LOG_TAG             "[GOOGLE_FHN]"
#define LOG_ERROR_ENABLE
#define LOG_DEBUG_ENABLE
#define LOG_INFO_ENABLE
#define LOG_DUMP_ENABLE
#define LOG_CLI_ENABLE
#include "log.h"

#define ATT_LOCAL_PAYLOAD_SIZE    (128)//(517)              //note: need >= 20
#define ATT_SEND_CBUF_SIZE        (64*2)                   //note: need >= 20,缓存大小，可修改
#define ATT_RAM_BUFSIZE           (ATT_CTRL_BLOCK_SIZE + ATT_LOCAL_PAYLOAD_SIZE + ATT_SEND_CBUF_SIZE)                   //note:
static u8 att_ram_buffer[ATT_RAM_BUFSIZE] __attribute__((aligned(4)));

#define INIT_PAIR_ADV_INTERVAL      150
#define SUBS_PAIR_ADV_INTERVAL      352

static const uint8_t google_model_id_used[3] = {0x48, 0xE5, 0x1E};
static const char google_public_key_used[64] = {
    0x3F, 0xD4, 0x33, 0xE2, 0x60, 0x15, 0xDD, 0xFE, 0x46, 0x29, 0x88, 0xD6, 0x46, 0xF6, 0x45, 0x1E,
    0x59, 0xAF, 0xEA, 0xDF, 0xAD, 0x10, 0x55, 0x33, 0x14, 0x80, 0xBC, 0x7B, 0x61, 0xE9, 0x2F, 0x93,
    0x11, 0x3F, 0xC5, 0x12, 0x2A, 0x5B, 0x99, 0xFC, 0xDF, 0x49, 0xDF, 0x4D, 0x7A, 0x50, 0x9F, 0xE8,
    0xB5, 0x5B, 0xBB, 0x33, 0x0D, 0xB9, 0x42, 0xC7, 0x7C, 0xB6, 0xCF, 0x35, 0xC3, 0x33, 0x09, 0x81
};
static const char google_private_key_used[32] = {
    0x1A, 0xFD, 0x9A, 0x90, 0xE7, 0x41, 0xA1, 0x9D, 0xE0, 0x51, 0x7E, 0x26, 0x1F, 0xC2, 0xC7, 0xFE,
    0x15, 0x1A, 0xDE, 0xEC, 0xA1, 0xFA, 0x44, 0x23, 0x95, 0x21, 0x45, 0xFB, 0x1C, 0x99, 0x41, 0xD6
};

#if (CONFIG_APP_FMY_FHN_DUAL)
extern void apple_fmy_protocol_exit(void);
u8 apple_fmy_protocol_exit_flag = 1;
#endif

// log debug
u8 gfp_debug_enable = 0xFF;
// 需要支持 Find Hub Network 功能，使能 gfps_fhn_enable
const u8 gfps_fhn_enable = 1;
// 如果gfps_fhn_enable = 1, 只支持 BLE 的设备(例如定位器), 需要使能 gfps_data_only_connection_enable
const u8 gfps_data_only_connection_enable = 1;
u8 gfps_component_num = 1;
u32 gfps_adv_close_time = 2 * 60; // 配网超时时间2min

extern int gfps_regiest_ble_state_cbk(void *cbk);

u8 test_bat_low_level = 0;
//重写弱函数，获取电量
extern u8 app_power_get_vbat_percent(void);
void generate_rfcomm_battery_data(u8 *data)
{
    u8 self_val = app_power_get_vbat_percent();

    if (gfps_fhn_enable) {
        u8 bat_level = 0;   // 用户可以自行修改电量等级阈值
        if (self_val > 80) {        // 满电
            bat_level = 0;
        } else if (self_val > 40) { // 中等
            bat_level = 1;
        } else if (self_val > 20) { // 低电
            bat_level = 2;
        } else {                    // 严重低电
            bat_level = 3;
        }
        if (test_bat_low_level) {
            bat_level = test_bat_low_level;
        }
        dult_set_battery_level(bat_level);
        fhn_set_bat_status((bat_level < 2) ? 1 : bat_level);
    }

    if (data != NULL) {
        data[0] = self_val;
        data[1] = 0;
        data[2] = 0;
        log_info("%s, l:%x, r:%x, case:%x", __func__, data[0], data[1], data[2]);
    }
}

const char gfps_fhn_name[] = "JL Wireless tag";
const char *gfps_ble_adv_name_get()
{
    return gfps_fhn_name;
}

static void port_io_init(uint32_t port_io, uint32_t dir)
{
    gpio_hw_set_die(IO_PORT_SPILT(port_io), 1);
    gpio_hw_set_pull_down(IO_PORT_SPILT(port_io), 0);
    gpio_hw_set_pull_up(IO_PORT_SPILT(port_io), 0);
    gpio_hw_set_direction(IO_PORT_SPILT(port_io), dir);
}

#if (SOUND_PASSIVE_BUZZER == GPTIMER_PWM_MODE)
// 无源蜂鸣器需要交流信号去驱动，用gptimer-pwm来推信号
#include "gptimer.h"
static u32 gptimer_pwm_id = 0;
static void fhn_sound_passive_buzzer_init(void)
{
    if (gptimer_pwm_id == 0) {
        const struct gptimer_config pwm_config = {
            .pwm.freq = DEV_SOUND_GPTIM_PWM_FREQ, //设置输出频率
            .pwm.duty = DEV_SOUND_GPTIM_PWM_DUTY, //设置占空比
            .pwm.port = ((u32)(SOUND_GPIO_PORT)) / 16, //设置pwm输出IO_ PORTA_02
            .pwm.pin = BIT(((u32)(SOUND_GPIO_PORT)) % 16), //设置pwm输出IO_PORTA_02
            .mode = GPTIMER_MODE_PWM, //设置工作模式
        };
        gptimer_pwm_id = gptimer_init(TIMER1, &pwm_config);
        log_info("gptimer pwm init id: 0x%x", gptimer_pwm_id);
    }
}

static void fhn_sound_passive_buzzer_deinit(void)
{
    if (gptimer_pwm_id) {
        gptimer_deinit(gptimer_pwm_id);
        log_info("gptimer pwm deinit id: 0x%x", gptimer_pwm_id);
        gptimer_pwm_id = 0;
    }
}
/*************************************************************************************************/
/*!
 *  \brief     提供开关sound
 *
 *  \param      [in] pwm_ch, on_off: 1 or 0
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
static void fhn_sound_passive_onoff(bool on_off)
{
    // 开关低功耗，pwm模块会在低功耗时被关闭
    fhn_state_idle_set_active(on_off);
    // 开、关pwm输出
    if (on_off) {
        gpio_set_mode(IO_PORT_SPILT(SOUND_GPIO_PORT), PORT_OUTPUT_LOW); //IO口设为输出
        gptimer_set_pwm_freq(gptimer_pwm_id, DEV_SOUND_GPTIM_PWM_FREQ);
        gptimer_set_pwm_duty(gptimer_pwm_id, DEV_SOUND_GPTIM_PWM_DUTY); //设置pwm占空比
        gptimer_start(gptimer_pwm_id); //启动timer
        gptimer_pwm_flip(gptimer_pwm_id); //pwm翻转
        log_info("pwm on");
    } else {
        gpio_set_mode(IO_PORT_SPILT(SOUND_GPIO_PORT), PORT_HIGHZ); //IO口设为高阻
        gptimer_pause(gptimer_pwm_id);
        log_info("pwm off");
    }
}
#endif

#if (SOUND_PASSIVE_BUZZER == LED_PWM_MODE)
// 无源蜂鸣器需要交流信号去驱动，用pwm_led来推信号,低功耗模式下可用
#include "led_api.h"
#include "pwm_led.h"
static void fhn_sound_passive_buzzer_init(void)
{
    const led_board_cfg_t buzzer_cfg = {
        .layout = ONE_IO_ONE_LED,
        .led0.port = SOUND_GPIO_PORT,  //设置输出io
        .led0.logic = BRIGHT_BY_HIGH,
        .led0.brightness = DEV_SOUND_PWM_DUTY,  //设置占空比
    };
    led_effect_board_init(&buzzer_cfg);
    log_info("buzzer init ");

}

static void fhn_sound_passive_buzzer_deinit(void)
{
    pwm_led_hw_close();
    log_info("buzzer deinit ");

}
/*************************************************************************************************/
/*!
 *  \brief     提供开关sound
 *
 *  \param      [in] pwm_ch, on_off: 1 or 0
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
static void fhn_sound_passive_onoff(bool on_off)
{

    LED_PLATFORM_DATA_BEGIN(sound_data)
    .ctl_option = CTL_LED0_ONLY,
     .ctl_mode = CYCLE_ONCE_BRIGHT,
      .ctl_cycle = 20,//*50 =1000
       .ctl_cycle_num = 0,
        .once_bright.bright_time = 10,//*50=500
                     LED_PLATFORM_DATA_END()
                     // 开、关pwm输出
    if (on_off) {
        led_effect_output(&sound_data);
        log_info("pwm on");
    } else {
        pwm_led_hw_close();
        log_info("pwm off");
    }
}
#endif

//重写弱函数，GFP-BLE配对认证成功后，需要先断开一个设备或者开可连接，等手机连接经典蓝牙
void gfps_before_pair_new_device(u8 *seeker_addr)
{
    log_info("%s, %s", __FILE__, __func__);
}

//重写弱函数, 获取谷歌fhn的配网状态, 0: 开始进入配网  1: 配网完成
void gfps_platform_state_callback(uint8_t state)
{
    log_info("gfps_platform_state_callback state %d", state);

    if (state == 0x01) {
#if (CONFIG_APP_FMY_FHN_DUAL)
        //记录谷歌fhn配网完成
        u8 protocol_init_state = 0x02; //GOOGLE_FHN_PAIRED_DONE
        syscfg_write(CFG_LAST_SW_APP_ID, (uint8_t *)&protocol_init_state, sizeof(protocol_init_state));
#endif
    }
}

int gfps_event_post(u32 event, void *buffer, uint16_t buffer_size)
{
    struct sys_event *e = event_pool_alloc();
    e->type = SYS_GFPS_EVENT;
    e->u.gfps.event = event;
    e->u.gfps.buffer = buffer;
    e->u.gfps.buffer_size = buffer_size;
//    log_info("gfps_app_evnet_post: event=%d,evt_data= %x,value=%02x,handler= %08x,", priv_event, evt_data, value, handler);
    main_application_operation_event(NULL, e);
    return 0;

}


/*************************************************************************************************/
/*!
 *  \brief      蓝牙状态回调
 *
 *  \param      [in]
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
void gfps_ble_state_cb(ble_state_e state)
{
    log_info(">>> ble state 0x%x", state);

    switch (state) {
    case BLE_ST_CONNECT:
        log_info("BLE_ST_CONNECT");
#if (CONFIG_APP_FMY_FHN_DUAL)
        if ((!get_gfps_pair_state()) && apple_fmy_protocol_exit_flag) {
            //谷歌fhn连接后退出苹果fmy
            apple_fmy_protocol_exit_flag = 0;
            apple_fmy_protocol_exit(); //退出苹果fmy协议
            //TODO:双findmy应用共用同个蜂鸣器, 苹果fmy退出后会关闭该蜂鸣器, 谷歌需要重新打开配置
            FHN_DEV_SOUND_INIT();
            FHN_DEV_SOUND_STATE(PORT_VALUE_LOW);
        }
#endif
        break;
    default:
        break;
    }
}

/*************************************************************************************************/
/*!
 *  \brief      配置系统时钟
 *
 *  \param      [in] 1: 160M    0: 48M
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
int fhn_set_clock_high_en(uint8_t enable)
{
    log_info("%s,%d", __FUNCTION__, enable);
    int sys_hz;
    if (sleep_overlay_get_owner() == OVERLAY_OWNER_TYPE_PMU) {
        if (enable) {
            sys_hz = TCFG_CLOCK_SYS_HZ_HIGH;
        } else {
            sys_hz = TCFG_CLOCK_SYS_HZ;
        }
        log_info("set sys_clock: %d HZ", sys_hz);
        clk_set("sys", sys_hz);
    } else {
        log_info("set sys_clock fail, overlay limit!!!");
    }
    return 0;
}

/*************************************************************************************************/
/*!
 *  \brief      模块初始化
 *
 *  \param      [in]
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/

void google_fhn_ble_profile_init(void)
{
    log_info("%s\n", __FUNCTION__);
}



uint16_t fhn_sound_ctrl_timer_id = 0;//蜂鸣器定时器
uint8_t  fhn_sound_onoff = 0;  //蜂鸣器状态
/*************************************************************************************************/
/*!
 *  \brief      定时处理蜂鸣器切换开关状态
 *
 *  \param      [in]
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
static void fhn_sound_timer_control(void *priv)
{
    FHN_DEV_SOUND_STATE(fhn_sound_onoff);
    fhn_sound_onoff = !fhn_sound_onoff;
}

/*************************************************************************************************/
/*!
 *  \brief      提供蜂鸣器开关操作操作处理
 *
 *  \param      [in] op
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
typedef enum {
    FHN_SOUND_INIT = 0,
    FHN_SOUND_START,
    FHN_SOUND_STOP,
} FHN_SOUND_OP_t;

static int fhn_sound_control(FHN_SOUND_OP_t op)
{
    log_info("func:%s,op= %d", __FUNCTION__, op);
    switch (op) {
    case FHN_SOUND_INIT:
        FHN_DEV_SOUND_INIT();
        FHN_DEV_SOUND_STATE(PORT_VALUE_LOW);
        break;

    case FHN_SOUND_START:
#if TCFG_PWMLED_ENABLE
        fhn_state_idle_set_active(true);
#endif
        fhn_sound_onoff = 1;
        if (!fhn_sound_ctrl_timer_id) {
            fhn_sound_ctrl_timer_id = sys_timer_add(NULL, fhn_sound_timer_control, SOUND_TICKS_MS);
        }
        break;

    case FHN_SOUND_STOP:
#if TCFG_PWMLED_ENABLE
        fhn_state_idle_set_active(false);
#endif

        if (fhn_sound_ctrl_timer_id) {
            sys_timer_del(fhn_sound_ctrl_timer_id);
            fhn_sound_ctrl_timer_id = 0;
        }
        FHN_DEV_SOUND_STATE(PORT_VALUE_LOW);
        break;

    default:
        break;
    }

    return 1;
}

/*************************************************************************************************/
/*!
 *  \brief      提供蜂鸣器响的场景
 *
 *  \param      [in] cnt_on ---响的次数
 *  \param      [in] cnt_10ms ---响的持续时间
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
void fhn_sound_set_effect(u8 cnt_on, u8 cnt_10ms)
{
    log_info("%s,%d,%d", __FUNCTION__, cnt_on, cnt_10ms);
#ifdef SOUND_GPIO_PORT
    for (u8 i = 0; i < cnt_on; i++) {
        FHN_DEV_SOUND_STATE(PORT_VALUE_HIGH);
        os_time_dly(cnt_10ms);
        FHN_DEV_SOUND_STATE(PORT_VALUE_LOW);
        os_time_dly(cnt_10ms);
    }
#endif
}

static u32 gfps_cur_sys_times_s = 0;
extern volatile u32 jiffies;
void gfps_get_seconds(void)
{
    static unsigned long last_jiffies = 0;
    static unsigned long long high = 0;   // 高位扩展，记录溢出次数
    unsigned long now = jiffies;

    // 检测溢出：当前值小于上次值说明发生了一次回绕
    if (now < last_jiffies) {
        high++;                           // 溢出计数加 1
    }
    last_jiffies = now;

    // 构建 64 位 jiffies 值：高位 * 2^32 + 低位
    uint64_t jiffies64 = (high << 32) | now;
    gfps_cur_sys_times_s = (u32)(jiffies64 / 100);               // 每 100 个 jiffies 为 1 秒
    //log_info("gfps_cur_sys_times_s = %d, jiffies = %d\n", gfps_cur_sys_times_s, now);
}

int gfps_event_callback(u32 event, void *buffer, uint16_t buffer_size)
{
    switch (event) {
    case GFPS_EVENT_PAIRING_TIMEOUT:
        log_info("GFPS_EVENT_PAIRING_TIMEOUT gfps power off");
        app_power_event_to_user(POWER_EVENT_POWER_SOFTOFF);
        break;
    case GFPS_EVENT_FHN_GET_SYS_TIME:
        gfps_get_seconds();
        memcpy(buffer, &gfps_cur_sys_times_s, 4);
        break;
    }
    return 0;
}

int gfps_message_deal_handler(int id, int opcode, u8 *data, u32 len)
{
    switch (opcode) {
    case APP_PROTOCOL_GFPS_RING_STOP_ALL:
        log_info("GFPS_RING_STOP_ALL");
        fhn_sound_control(FHN_SOUND_STOP);
        break;
    case APP_PROTOCOL_GFPS_RING_RIGHT:
        log_info("GFPS_RING_RIGHT");
        fhn_sound_control(FHN_SOUND_START);
        break;
    case APP_PROTOCOL_GFPS_RING_LEFT:
        log_info("GFPS_RING_LEFT");
        fhn_sound_control(FHN_SOUND_START);
        break;
    case APP_PROTOCOL_GFPS_RING_ALL:
        log_info("GFPS_RING_ALL");
        fhn_sound_control(FHN_SOUND_START);
        break;
    }
    return 0;
}

void google_fhn_common_init(void)
{
    log_info("%s\n", __FUNCTION__);

    le_device_db_init();
    app_ble_sm_init(IO_CAPABILITY_NO_INPUT_NO_OUTPUT, SM_AUTHREQ_MITM_PROTECTION | SM_AUTHREQ_BONDING, 7, 0);
    app_ble_init();
    ble_op_multi_att_send_init(att_ram_buffer, ATT_RAM_BUFSIZE, ATT_LOCAL_PAYLOAD_SIZE);
}

void google_fhn_protocol_init(void)
{
    log_info("%s\n", __FUNCTION__);

    gfps_ble_profile_init();
    //gfps_is_tws_master_callback_register(check_tws_master_role);
    gfps_message_callback_register(gfps_message_deal_handler);
    gfps_set_model_id((uint8_t *)google_model_id_used);
    gfps_set_anti_spoofing_public_key((char *)google_public_key_used);
    gfps_set_anti_spoofing_private_key((char *)google_private_key_used);
    gfps_register_task_event_post(gfps_event_post);
    gfps_register_event_callback(gfps_event_callback);
    gfps_regiest_ble_state_cbk(gfps_ble_state_cb);
    gfps_tx_power_set((u8) - 20);
    gfps_all_init();
    if (gfps_fhn_enable) {
        generate_rfcomm_battery_data(NULL);
        // 用户可以在这里调用接口修改一些产品信息相关的配置，接口都在 gfps_platform_api.h
        // 例如
        dult_set_battery_type(1); // 0x01 : Non-rechargeable battery
    }

    fhn_device_init();
    fhn_sound_ctrl_timer_id = 0;
    fhn_sound_onoff = 0;
}

void google_fhn_bt_ble_init(void)
{
    log_info("%s\n", __FUNCTION__);
    log_info("ble_file: %s", __FILE__);

    google_fhn_common_init();
    google_fhn_protocol_init();
}

void fhn_device_init()
{
    fhn_sound_control(FHN_SOUND_INIT);

    fhn_sound_set_effect(2, 10);
}

void fhn_device_deinit()
{
    FHN_DEV_SOUND_DEINIT();
}

/*************************************************************************************************/
/*!
 *  \brief      协议退出
 *
 *  \param      [in]
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
void google_fhn_protocol_exit(void)
{
    log_info("%s\n", __FUNCTION__);
    gfps_all_exit();

    if (fhn_sound_ctrl_timer_id) {
        sys_timer_del(fhn_sound_ctrl_timer_id);
        fhn_sound_ctrl_timer_id = 0;
    }
    fhn_sound_onoff = 0;
}

/*************************************************************************************************/
/*!
 *  \brief      模块退出
 *
 *  \param      [in]
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
void google_fhn_bt_ble_exit(void)
{
    log_info("%s\n", __FUNCTION__);

    google_fhn_protocol_exit();
    app_ble_exit();
}

/*************************************************************************************************/
/*!
 *  \brief      模块开发使能
 *
 *  \param      [in]
 *
 *  \return
 *
 *  \note
 */
/*************************************************************************************************/
void google_fhn_ble_module_enable(uint8_t en)
{
    log_info("%s\n", __FUNCTION__);
}

// GFP 进入配对模式，在线程调用
void gfps_set_pair_mode_by_user_in_task(u8 disconn_ble)
{
    if (disconn_ble) {
        gfps_disconnect(NULL);
    }
    gfps_adv_interval_set(INIT_PAIR_ADV_INTERVAL);
    set_gfps_pair_state(0);
    gfps_bt_ble_adv_enable(0);
    gfps_bt_ble_adv_enable(1);
}

void gfps_set_pair_mode_by_user_test(void *priv)
{
    gfps_set_pair_mode_by_user_in_task(1);
}

extern int fhn_ring_stop(u8 stop_reason);
void fhn_ring_test(void *priv)
{
    fhn_ring_stop(0x03);
}

extern void gfps_factory_reset(void);
extern void cpu_reset(void);
void fhn_factory_reset_test(void *priv)
{
    gfps_factory_reset();
    cpu_reset();
}

extern void dult_set_identifier_enable(u8 enable);
void dult_set_identifier_enable_test(void *priv)
{
    dult_set_identifier_enable(1);
}

void gfps_test_bat_low_level(void *priv)
{
    test_bat_low_level = 3;
    generate_rfcomm_battery_data(NULL);
}

void google_fhn_key_deal_test(uint8_t key_type, uint8_t key_value)
{
    log_info(">>>>>>>>>> google_fhn key test %d %d", key_type, key_value);
    if (key_value ==  TCFG_ADKEY_VALUE0) {
        switch (key_type) {
        case KEY_EVENT_CLICK:
            if (fhn_sound_ctrl_timer_id) {
                log_info("####################### fhn_ring_stop");
                sys_timeout_add(NULL, fhn_ring_test, 1);
            }
#if 0
            else {
                log_info("####################### gfps_set_pair_mode_by_user");
                fhn_sound_set_effect(1, 10);
                sys_timeout_add(NULL, gfps_set_pair_mode_by_user_test, 1);
            }
#endif
            break;
        case KEY_EVENT_DOUBLE_CLICK:
            log_info("####################### dult_set_identifier_enable");
            fhn_sound_set_effect(1, 10);
            sys_timeout_add(NULL, dult_set_identifier_enable_test, 1);
            break;
        case KEY_EVENT_TRIPLE_CLICK:
#if 0
            log_info("#######################  gfps_test_bat_low_level");
            sys_timeout_add(NULL, gfps_test_bat_low_level, 1);
#endif
            break;
        case KEY_EVENT_FOURTH_CLICK:
            log_info("####################### gfps_factory_reset");
            fhn_sound_set_effect(1, 100);
            sys_timeout_add(NULL, fhn_factory_reset_test, 1);
            break;
        case KEY_EVENT_LONG:
            log_info("####################### gfps power off");
            app_power_event_to_user(POWER_EVENT_POWER_SOFTOFF);
            break;
        }
    }
}

#endif


