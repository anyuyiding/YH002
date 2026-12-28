#ifndef _LED_DP_CTRL_H
#define _LED_DP_CTRL_H

#include "typedef.h"

/*
 * 蓝灯灯效控制(PB1)
 *
 * 双模式, 运行时切换:
 *   默认(上电/未连接APP) : 普通IO电平灯, 完全不使用 gptimer
 *   APP认证通过后        : 切到 PWM 灯效(gptimer), 支持呼吸
 *   APP断开              : 切回普通IO
 *
 * 注意: gptimer 只在 APP 认证后被初始化, 蓝牙测试盒连接/升级期间
 *       永远是普通IO模式, 避免 gptimer 内部断言 chip_reset() 复位整机。
 */

void led_dp_init(void);                         // 初始化(默认普通IO, 灭灯)
void led_dp_set_pwm_mode(u8 en);                // 1=切PWM灯效(APP认证后), 0=回普通IO(断开时)
void led_dp_blink(u32 interval_ms);             // 闪烁, interval_ms 为半周期(亮/灭各interval_ms)
void led_dp_on(void);                           // 长亮
void led_dp_off(void);                          // 灭灯
void led_dp_breath(void);                       // 呼吸灯效(PWM模式下有效, IO模式退化为长亮)

/* 深睡锁: 闪烁/呼吸期间为1, 阻止系统进入深度休眠; 灭灯/常亮时为0, 允许深睡 */
extern volatile u8 led_dp_blink_lock;

#endif
