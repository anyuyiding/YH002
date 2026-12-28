#include "app_config.h"
#if (TCFG_APP_RTC_EN)   //需要打开此宏才能使用rtc模块

#include "rtc/rtc_dev.h"
#include "asm/power_interface.h"

#ifdef CONFIG_DEBUG_ENABLE
#define log_info(x, ...)  printf("[RTC_DEMO]" x " ", ## __VA_ARGS__)
#define log_info_hexdump  put_buf
#else
#define log_info(...)
#define log_info_hexdump(...)
#endif

static struct sys_time def_sys_time = {  //初始化系统时间
    .year = 2020,
    .month = 1,
    .day = 1,
    .hour = 0,
    .min = 0,
    .sec = 0,
};

struct sys_time rtc_time_test = {    //写时钟接口测试
    .year = 2024,
    .month = 11,
    .day = 30,
    .hour = 23,
    .min = 59,
    .sec = 50,
};

struct sys_time alarm_time_test = {  //写闹钟接口测试
    .year = 2024,
    .month = 12,
    .day = 1,
    .hour = 0,
    .min = 0,
    .sec = 10,
};

void rtc_alm_isr(const struct rtc_event_t *ev)    //闹钟回调函数测试
{
    if (ev->event & BIT(RTC_ALARM_EVENT)) {
        log_info("alarm_timeout!!!\n\n");
    }
}

struct rtc_dev_platform_data rtc_config_test = {
    .default_sys_time = &def_sys_time,   //配置默认系统时钟
    .cbfun = rtc_alm_isr,
};

static u32 rtc_num = 0;

#define    SET_TIME_WAKEUP_RTC    0    //单独测试定时唤醒可打开这个


// 时间、闹钟打印，PA9可用于关机
void rtc_dump_test()
{
    //时间打印
    struct sys_time tmp_time;
    rtc_read_time(&tmp_time);
    printf("rtc_rtc_read_time: %d-%d-%d %d:%d:%d\n", tmp_time.year, tmp_time.month, tmp_time.day, tmp_time.hour, tmp_time.min, tmp_time.sec);
    rtc_read_alarm(&tmp_time);                  //读当前alarm时间
    printf("rtc_rtc_read_alarm: %d-%d-%d %d:%d:%d\n", tmp_time.year, tmp_time.month, tmp_time.day, tmp_time.hour, tmp_time.min, tmp_time.sec);
    rtc_num++;
    if (rtc_num > 10) {
        //soff
        power_set_soft_poweroff();
    }
}

void rtc_demo(void)
{
#if SET_TIME_WAKEUP_RTC
    rtc_lptmr_wakeup_enable(30000);
    power_set_soft_poweroff();
#endif

    rtc_init(&rtc_config_test);
    log_info("rtc_is_alm_en:%d\n", rtc_is_alarm_en()); //获取闹钟是否使能
    struct sys_time tmp_time;
    rtc_read_time(&tmp_time);
    log_info("rtc_read_init_time: %d-%d-%d %d:%d:%d\n",
             tmp_time.year, tmp_time.month, tmp_time.day, tmp_time.hour, tmp_time.min, tmp_time.sec);

    //只在第一次上电配置
    if (is_reset_source(P33_VDDIO_POR_RST)) {
        void reset_source_dump();
        reset_source_dump();
        /********测试系统时钟读写接口********/
        rtc_read_time(&tmp_time);
        log_info("rtc_read_time_before: %d-%d-%d %d:%d:%d\n",
                 tmp_time.year, tmp_time.month, tmp_time.day, tmp_time.hour, tmp_time.min, tmp_time.sec);
        rtc_write_time(&rtc_time_test);
        rtc_read_time(&tmp_time);
        log_info("rtc_read_time_after: %d-%d-%d %d:%d:%d\n",
                 tmp_time.year, tmp_time.month, tmp_time.day, tmp_time.hour, tmp_time.min, tmp_time.sec);

        /********测试系统闹钟读写接口********/
        rtc_read_alarm(&tmp_time);                  //读当前alarm时间
        log_info("rtc_read_alarm_before: %d-%d-%d %d:%d:%d\n",
                 tmp_time.year, tmp_time.month, tmp_time.day, tmp_time.hour, tmp_time.min, tmp_time.sec);
        rtc_alarm_switch(1);
        rtc_write_alarm(&alarm_time_test);          //修改alarm时间
        rtc_read_alarm(&tmp_time);                  //读当前alarm时间
        log_info("rtc_read_alarm_after: %d-%d-%d %d:%d:%d\n",
                 tmp_time.year, tmp_time.month, tmp_time.day, tmp_time.hour, tmp_time.min, tmp_time.sec);

    }
    sys_timer_add(NULL, rtc_dump_test, 1000);
}
#endif
