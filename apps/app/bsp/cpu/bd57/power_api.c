#include "power_interface.h"
#include "app_config.h"
#include "gpio.h"
#include "syscfg_id.h"
#include "gpadc.h"
#include "sys_timer.h"
#include "app_power_mg.h"
#include "btcontroller_modules.h"
#include "power_api_head.h"
#include "msg.h"

#define LOG_TAG_CONST       PMU
#define LOG_TAG             "[PMU]"
#include "log.h"


#define SLEEP_MIN_TIME_US    3000
//标识overlay 拥有者,上电和请求sleep低功耗进入默认为PMU占用
static u8 sleep_overlay_owner; //overlay_owner_type_e

//控制是否跑sleep代码检查,
//当确定场景不执行低功耗,可控制跑低功耗流程检查,目的可减少读flash代码操作的功耗
//可控制低功耗进入,以及overlay互斥使用,bit-map
static u32 sleep_check_enable = 0xffffffff;
#define CHECK_SLEEP_RUN_ENABLE()  (sleep_check_enable == 0xffffffff)

/*-----------------------------------------------------------------------
 */
//overlay  sleep代码检查重新加载,softoff 和 poweroff都会用到
//调用该接口默认允许加载PMU代码
void sleep_overlay_check_reload(void)
{
    if (sleep_overlay_owner != OVERLAY_OWNER_TYPE_PMU) {
        log_info("sleep_overlay_reload PMU");
        local_irq_disable();

        if (!CHECK_SLEEP_RUN_ENABLE()) {
            local_irq_enable();
            return;
        }

        lowpower_init();
        sleep_overlay_owner = OVERLAY_OWNER_TYPE_PMU;
        local_irq_enable();
    }
}

//overlay 挂载,调用前确保可被占用使用, 跟 sleep_overlay_set_destroy 配套调用
void sleep_overlay_set_destroy(overlay_owner_type_e new_owner)
{
    if (new_owner == sleep_overlay_owner) {
        return;
    }

    //NULL或pmu使用时，可占用
    if (sleep_overlay_owner == OVERLAY_OWNER_TYPE_NULL || sleep_overlay_owner == OVERLAY_OWNER_TYPE_PMU) {
        //log_info("overlay change owner: new=%d, old=%d", new_owner, sleep_overlay_owner);
        local_irq_disable();
        if (sleep_overlay_owner == OVERLAY_OWNER_TYPE_PMU) {
            //release PMU
            lowpower_uninit();
        }
        sleep_overlay_owner = new_owner;
        local_irq_enable();

    } else {
        //不能占用,处理冲突
        ASSERT(0, "overlay is busy: cur=%d, new=%d", sleep_overlay_owner, new_owner);
    }
}

//获取overlay 占用者
u8 sleep_overlay_get_owner(void)
{
    return sleep_overlay_owner;
}

//判断overlay是否可被占用
u8 sleep_overlay_is_idle(void)
{
    if (sleep_overlay_owner == OVERLAY_OWNER_TYPE_NULL || sleep_overlay_owner == OVERLAY_OWNER_TYPE_PMU) {
        return TRUE;
    }
    return FALSE;
}

//模块释放 overlay 占用, 跟 sleep_overlay_set_destroy 配套调用
bool sleep_overlay_owner_release(overlay_owner_type_e cur_owner)
{
    bool ret = true;

    local_irq_disable();
    if (sleep_overlay_owner == cur_owner || cur_owner == OVERLAY_OWNER_TYPE_NULL) {
//        sleep_overlay_owner = OVERLAY_OWNER_TYPE_NULL;
        //默认加载PMU
        lowpower_init();
        sleep_overlay_owner = OVERLAY_OWNER_TYPE_PMU;

    } else {
        ret = false;
    }
    local_irq_enable();

    if (ret == false) {
        log_info("err:owner already destroy,%d != %d!!!", sleep_overlay_owner, cur_owner);
    }
    return ret;
}


//控制是否执行低功耗流程执行,以达到节省读flash代码执行的操作
void sleep_run_check_enalbe(u8 enable, sleep_ctrl_type_e user_type)
{
    u32 bit_map = 1 << user_type;
    if (enable) {
        sleep_check_enable |= bit_map;
    } else {
        sleep_check_enable &= ~bit_map;
    }
}

/*-----------------------------------------------------------------------
 *上层进入低功耗接口
 *
 */
void clock_switch_48m_for_lp();
void clock_restore_for_lp();

LP_RUNCODE_AT(.lp_running.bsp.text)
void sys_power_down(u32 usec)
{
#if TCFG_LOWPOWER_LOWPOWER_SEL

    if (!CHECK_SLEEP_RUN_ENABLE()) {
        __asm__ volatile("idle");
        return;
    }

#if TCFG_USER_BLE_ENABLE
    if (check_cmac_wakeup_event_hanppened() == false) {
        //SYS_IO_DEBUG_H(A, 13);
        __asm__ volatile("idle");
    }
    //SYS_IO_DEBUG_L(A, 13);

    //优先判断ble，减少查询代码的耗时
    /* SYS_IO_DEBUG_H(A, 2); */
    if (check_cmac_is_busy()) {
        return;
    }
    /* SYS_IO_DEBUG_L(A, 2); */
#else
    __asm__ volatile("idle");
#endif

    //    putchar('{');
    u32 sys_timer_idle_us;

    //step:3睡眠前做预擦除动作
    //sysmem_pre_erase_api();

    //check overlay
    if (sleep_overlay_owner) {
        sleep_overlay_check_reload();
    }

    if (usec == LOW_POWER_KEEP) {
        wdt_disable();//close dog
    } else {
        //step:1获取系统定时器可休眠时间
        sys_timer_idle_us = get_sys_timer_sleep_time(NULL);
        //step:2计算出系统可休眠时间
        usec = MIN(sys_timer_idle_us, usec);
    }

    if (usec < SLEEP_MIN_TIME_US) {
        return;
    }

//    SYS_IO_DEBUG_H(A, 3);
    //step:4进入睡眠
    vPortSuppressTicksAndSleep(usec);
//    SYS_IO_DEBUG_L(A, 3);

    if (usec == LOW_POWER_KEEP) {
        wdt_enable();//open dog
    }

#ifdef CONFIG_DEBUG_ENABLE
    local_irq_disable();
    if (CHECK_SLEEP_RUN_ENABLE()) {
        lowpower_dump();
    }
    local_irq_enable();
#endif

    //    adc_exit_power_down_update();

//    putchar('}');
#endif
}


LP_RUNCODE_AT(.lp_running.query.text)
static u8 sleep_check_idle_query(void)
{
    return CHECK_SLEEP_RUN_ENABLE();
}

REGISTER_LP_TARGET(sleep_check_en_target) = {
    .name = "sleep_check_en",
    .is_idle = sleep_check_idle_query,
};




