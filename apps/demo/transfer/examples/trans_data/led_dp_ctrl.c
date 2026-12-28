#include "includes.h"
#include "gpio.h"
#include "gptimer.h"
#include "led_dp_ctrl.h"

#define LOG_TAG_CONST       LED_DP
#define LOG_TAG             "[LED_DP]"
#define LOG_ERROR_ENABLE
#define LOG_INFO_ENABLE
#include "log.h"

/*
 * 灯效: 双模式, 运行时切换
 *   默认        : 普通IO电平灯(PB1推挽输出) —— 完全不碰 gptimer
 *   APP认证成功 : 切到 PWM 灯效(PB1, gptimer PWM), 支持亮/灭/闪烁/呼吸
 *   断开APP     : 立刻切回普通IO, 并把 PB1 从定时器输出释放回 GPIO
 *
 * !!! 为什么必须这样 !!!
 * SDK 的 gptimer 接口(gptimer_init/start/pause/pwm_enable/pwm_disable/
 * resume/set_pwm_duty) 内部都会校验该 tid 的登记表, 一旦状态不一致
 * 会直接调用 chip_reset() 复位整机(见 libs/cpu/bd57/gptimer_utils.c:34/90/136/172)。
 * 蓝牙测试盒升级时盒子会反复快速连/断(探测), 每次断开都会走一遍灯效切换,
 * 一旦触发上面的断言 -> 整机复位 -> 升级中断(reason 0x08/0x13)。
 *
 * 所以: 只有 APP 认证通过(真正在正常使用)时才初始化并使用 gptimer;
 *       盒子连接不会认证, 全程走普通IO, 永远不会碰到 gptimer。
 *
 * 另外 gptimer 只 init 一次, 永不 deinit, 也不用 pause/disable/resume,
 * 亮灭/闪烁/呼吸全部只靠 gptimer_set_pwm_duty() 改占空比(0=灭)。
 */
#define LED_DP_IO_EN        0       /* 0:PWM实现(可运行时切回IO)  1:只有普通IO */

/* PWM灯: PB1 控制蓝灯, 高电平点亮 */
#define LED_BLUE_PORT       IO_PORTB_01
#define LED_PWM_FREQ_HZ     2000        /* PWM频率, 2KHz, 无频闪 */
#define LED_PWM_DUTY_MAX    10000       /* gptimer占空比范围 0~10000 */
#define LED_PWM_BRIGHTNESS  10000       /* 常亮/闪烁时的占空比(亮度) */

/* 呼吸灯每20ms更新一次占空比, 步进200, 约1s渐亮/1s渐暗 */
#define LED_BREATH_PERIOD_MS    20
#define LED_BREATH_STEP         200

static u32 led_timer_id = 0;
static u8  led_cur_state = 0;   /* 0=灭 1=亮 2=闪烁 3=呼吸 */

/* 深睡锁: 闪烁/呼吸时=1阻止深睡, 灭灯/常亮时=0放行深睡 */
volatile u8 led_dp_blink_lock = 0;

/* 停止灯效定时器 */
static void led_stop_timer(void)
{
    if (led_timer_id) {
        sys_timer_del(led_timer_id);
        led_timer_id = 0;
    }
}

#if LED_DP_IO_EN

/* ======================= 方案一: 只有普通IO电平灯 ======================= */
#define LED_DP_PIN      PORT_PIN_1

static u8 led_output_level = 0;

static inline void led_set_level(u8 level)
{
    gpio_set_mode(PORTB, LED_DP_PIN, level ? PORT_OUTPUT_HIGH : PORT_OUTPUT_LOW);
    led_output_level = level;
}

static void led_timer_cb(void *priv)
{
    if (led_cur_state == 2) {
        led_set_level(!led_output_level);
    }
}

void led_dp_init(void)
{
    led_set_level(0);
    led_cur_state = 0;
    led_dp_blink_lock = 0;
    log_info("led_dp_init(io)");
}

void led_dp_set_pwm_mode(u8 en)
{
    (void)en;
}

void led_dp_blink(u32 interval_ms)
{
    led_stop_timer();
    led_cur_state = 2;
    led_dp_blink_lock = 1;
    led_set_level(1);
    if (interval_ms == 0) {
        interval_ms = 500;
    }
    led_timer_id = sys_timer_add(NULL, led_timer_cb, interval_ms);
    log_info("led_dp_blink(io) %dms", interval_ms);
}

void led_dp_on(void)
{
    led_stop_timer();
    led_cur_state = 1;
    led_dp_blink_lock = 0;
    led_set_level(1);
    log_info("led_dp_on(io)");
}

void led_dp_off(void)
{
    led_stop_timer();
    led_cur_state = 0;
    led_dp_blink_lock = 0;
    led_set_level(0);
    log_info("led_dp_off(io)");
}

void led_dp_breath(void)
{
    led_dp_on();
}

#else

/* ======================= 方案二: IO + PWM 双模式 ======================= */
static u32 led_pwm_id   = GPTIMER_ERR_INIT_FAIL;  /* 0xFF = 未分配 */
static u8  led_pwm_ok   = 0;                      /* 1 = gptimer 已分配可用 */
static u8  led_pwm_mode = 0;                      /* 0 = 当前走普通IO, 1 = 走PWM */
static u16 led_pwm_duty = 0;
static s16 led_breath_step = LED_BREATH_STEP;

/* 统一的输出接口: 按当前模式输出, 只改占空比/电平, 不启停定时器 */
static void led_pwm_set_duty(u16 duty)
{
    if (duty > LED_PWM_DUTY_MAX) {
        duty = LED_PWM_DUTY_MAX;
    }
    led_pwm_duty = duty;

    if (led_pwm_ok && led_pwm_mode) {
        gptimer_set_pwm_duty(led_pwm_id, duty);
        return;
    }
    /* 普通IO模式: 高=亮, 低=灭 */
    gpio_set_mode(IO_PORT_SPILT(LED_BLUE_PORT),
                  duty ? PORT_OUTPUT_HIGH : PORT_OUTPUT_LOW);
}

/* 首次进入PWM模式时才初始化(只做一次, 永不deinit) */
static void led_pwm_init_once(void)
{
    const struct gptimer_config cfg = {
        .pwm.freq = LED_PWM_FREQ_HZ,
        .pwm.duty = 0,
        .pwm.port = (enum gpio_port)(((u32)LED_BLUE_PORT) / 16),
        .pwm.pin  = BIT(((u32)LED_BLUE_PORT) % 16),
        .mode     = GPTIMER_MODE_PWM,
    };

    if (led_pwm_ok) {
        return;
    }

    led_pwm_id = gptimer_init(TIMERx, &cfg);
    if (led_pwm_id == GPTIMER_ERR_INIT_FAIL) {
        led_pwm_ok = 0;
        log_error("led_pwm_init fail -> keep io");
        return;
    }

    led_pwm_ok = 1;
    gptimer_start(led_pwm_id);        /* 只在这里 start 一次 */
    gptimer_pwm_enable(led_pwm_id);   /* 之后一直保持使能, 用占空比控制亮灭 */
    led_pwm_duty = 0;
    log_info("led_pwm_init_v3 ok, tid:%d", led_pwm_id);
}

/* 把 PB1 从定时器PWM输出释放回普通GPIO */
static void led_pwm_detach_pin(void)
{
    if (!led_pwm_ok) {
        return;
    }
    gptimer_set_pwm_duty(led_pwm_id, 0);          /* 先让输出变低 */
    gpio_disable_function(IO_PORT_SPILT(LED_BLUE_PORT),
                          (enum gpio_function)(PORT_FUNC_TIMER0_PWM + led_pwm_id));
    gpio_set_mode(IO_PORT_SPILT(LED_BLUE_PORT), PORT_OUTPUT_LOW);
}

/*
 * 切换灯效模式(由 APP 连接/断开事件调用)
 *   en = 1: APP 认证通过, 切到 PWM 灯效
 *   en = 0: APP 断开, 切回普通IO(盒子升级期间就是这种状态, 不碰 gptimer)
 */
void led_dp_set_pwm_mode(u8 en)
{
    if (en) {
        led_pwm_init_once();
        if (!led_pwm_ok) {
            led_pwm_mode = 0;
            return;
        }
        led_pwm_mode = 1;
        led_pwm_set_duty(led_pwm_duty);
    } else {
        if (led_pwm_mode) {
            led_pwm_detach_pin();
        }
        led_pwm_mode = 0;
        gpio_set_mode(IO_PORT_SPILT(LED_BLUE_PORT),
                      led_pwm_duty ? PORT_OUTPUT_HIGH : PORT_OUTPUT_LOW);
    }
    log_info("led mode -> %s", led_pwm_mode ? "PWM" : "IO");
}

/* 闪烁/呼吸定时器回调 */
static void led_timer_cb(void *priv)
{
    if (led_cur_state == 2) {
        led_pwm_set_duty(led_pwm_duty ? 0 : LED_PWM_BRIGHTNESS);
    } else if (led_cur_state == 3) {
        s32 duty = (s32)led_pwm_duty + led_breath_step;

        if (duty >= LED_PWM_BRIGHTNESS) {
            duty = LED_PWM_BRIGHTNESS;
            led_breath_step = -led_breath_step;
        } else if (duty <= 0) {
            duty = 0;
            led_breath_step = -led_breath_step;
        }
        led_pwm_set_duty((u16)duty);
    }
}

void led_dp_init(void)
{
    led_stop_timer();
    led_cur_state = 0;
    led_dp_blink_lock = 0;
    led_pwm_duty = 0;
    led_pwm_mode = 0;          /* 上电默认普通IO, 不初始化gptimer */
    gpio_set_mode(IO_PORT_SPILT(LED_BLUE_PORT), PORT_OUTPUT_LOW);
    log_info("led_dp_init(io默认, APP认证后才切PWM)");
}

/* 闪烁: interval_ms 为半周期 */
void led_dp_blink(u32 interval_ms)
{
    led_stop_timer();
    led_cur_state = 2;
    led_dp_blink_lock = 1;
    led_pwm_set_duty(LED_PWM_BRIGHTNESS);
    if (interval_ms == 0) {
        interval_ms = 500;
    }
    led_timer_id = sys_timer_add(NULL, led_timer_cb, interval_ms);
    log_info("led_dp_blink %dms (%s)", interval_ms, led_pwm_mode ? "PWM" : "IO");
}

void led_dp_on(void)
{
    led_stop_timer();
    led_cur_state = 1;
    led_dp_blink_lock = 0;
    led_pwm_set_duty(LED_PWM_BRIGHTNESS);
}

void led_dp_off(void)
{
    led_stop_timer();
    led_cur_state = 0;
    led_dp_blink_lock = 0;
    led_pwm_set_duty(0);
}

/* 呼吸灯: 只有 PWM 模式才是真呼吸, IO 模式退化为常亮 */
void led_dp_breath(void)
{
    if (!led_pwm_mode) {
        led_dp_on();
        return;
    }
    led_stop_timer();
    led_cur_state = 3;
    led_dp_blink_lock = 1;
    led_breath_step = LED_BREATH_STEP;
    led_pwm_set_duty(0);
    led_timer_id = sys_timer_add(NULL, led_timer_cb, LED_BREATH_PERIOD_MS);
    log_info("led_dp_breath(pwm)");
}

#endif  /* LED_DP_IO_EN */
