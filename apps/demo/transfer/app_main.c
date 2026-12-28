/*********************************************************************************************
    *   Filename        : app_main.c

    *   Description     :

    *   Copyright:(c)JIELI  2011-2019  @ , All Rights Reserved.
*********************************************************************************************/
#include "includes.h"
#include "app_config.h"
#include "app_action.h"
#include "app_main.h"
#include "app_power_mg.h"
#include "app_modules.h"
#include "msg.h"
#include "my_malloc.h"
#include "code_v2/update.h"

#define LOG_TAG_CONST       APP
#define LOG_TAG             "[APP]"
#define LOG_ERROR_ENABLE
#define LOG_DEBUG_ENABLE
#define LOG_INFO_ENABLE
/* #define LOG_DUMP_ENABLE */
#define LOG_CLI_ENABLE
#include "log.h"
/* #include "debug.h" */

//*********************************************************************************//
//                sdk 堆栈、堆、蓝牙ram的分配定义                                  //
//*********************************************************************************//
int _sstack_top[1] sec_used(.sstack_top);//fixed
int _ustack_top[1] sec_used(.ustack_top);//fixed

//for ld.c link
static int _sstack_space[SYS_STACK_SIZE_ALL / 4] sec_used(.sstack);
static int _ustack_space[USR_STACK_SIZE_ALL / 4] sec_used(.ustack);

static int _sys_heap_space[SYS_HEAP_SIZE / 4] sec_used(.sec_sys_heap);//最少占用
static int _bt_nk_ram_min[BT_NK_RAM_SIZE_ALL / 4] sec_used(.sec_bt_nk_ram);//最少占用
static int _bt_nv_ram_min[BT_NV_RAM_SIZE_ALL / 4] sec_used(.sec_bt_nv_ram);//最少占用

//*********************************************************************************//
static struct application *main_application_operation_state(struct application *app, enum app_state state);

//*********************************************************************************//
//                                  中断优先级配置                                 //
//*********************************************************************************//
const int IRQ_IRTMR_IP        = 6;	//红外接收
const int IRQ_WFILE_IP        = 1;	//no use
const int IRQ_ADC_IP          = 1;	//adc
const int IRQ_TICKTMR_IP      = 3;	//tick_timer
const int IRQ_USB_IP	      = 3;	//usb
const int IRQ_SD_IP		      = 3;	//sd
const int IRQ_CTMU_IP	      = 2;	//no use
const int IRQ_LEDC_IP         = 1;	//no use
const int IRQ_SLCD_IP         = 2;	//no use
//BT
const int IRQ_BT_TIMEBASE_IP  = 6;   //BT TIMEBASE
const int IRQ_BLE_EVENT_IP    = 5;   //BT RX_EVT
const int IRQ_BLE_RX_IP       = 5;   //BT RX
const int IRQ_BTSTACK_MSG_IP  = 4;   //BT STACK
const int IRQ_BREDR_IP        = 3;   //no use
const int IRQ_BT_RXMCH_IP     = 3;   //no use
const int IRQ_AES_IP          = 3;   //aes

extern void timer_task_scan();
LP_RUNCODE_AT(.lp_running.app.text)
void app_timer_loop(void)
{
    timer_task_scan();
}

APP_VAR app_var;

void app_var_init(void)
{
    app_var.auto_off_time =  0; //TCFG_AUTO_SHUT_DOWN_TIME;
    app_var.warning_tone_v = 340;
    app_var.poweroff_tone_v = 330;
}

__attribute__((weak))
u8 get_charge_online_flag(void)
{
    return 0;
}

void clr_wdt(void);

void check_power_on_key(void)
{
#if TCFG_POWER_ON_NEED_KEY

    u32 delay_10ms_cnt = 0;
    while (1) {
        clr_wdt();
        os_time_dly(1);

        extern u8 get_power_on_status(void);
        if (get_power_on_status()) {
            log_info("+");
            extern void set_key_poweron_flag(u8 flag);
            set_key_poweron_flag(1);
            delay_10ms_cnt++;
            if (delay_10ms_cnt > 70) {
                return;
            }
        } else {
            log_info("-");
            delay_10ms_cnt = 0;
            log_info("enter softpoweroff\n");
            power_set_soft_poweroff();
        }
    }
#endif
}

void app_main()
{
    //TODO
    /* if (!UPDATE_SUPPORT_DEV_IS_NULL()) { */
    /*     int update = 0; */
    /*     update = update_result_deal(); */
    /* } */

#if UPDATE_V2_EN
    /* 初始化检查升级状态, 测试盒升级后要关机, APP-OTA升级后要开机*/
    update_success_boot_check();
#endif

    log_info(">>>>>>>>>>>>>>>>>app_main...\n");

    log_info("nk_malloc: %08x,%04x, nv_malloc: %08x,%04x", NK_RAM_MALLOC_START_ADDR, NK_RAM_MALLOC_SIZE,
             NV_RAM_MALLOC_START_ADDR, NV_RAM_MALLOC_SIZE);

    log_info("sstack:size,top= %04x, %08x,ustack:size,top= %04x, %08x", sizeof(_sstack_space), _sstack_top, sizeof(_ustack_space), _ustack_top);

#if TCFG_POWER_ON_NEED_KEY
    if (!is_reset_source(P33_SOFT_RST)) {
        check_power_on_key();
    }
#endif

#if TCFG_SYS_LVD_EN
    app_power_vbat_check();
#endif

    main_application_operation_state(NULL, APP_STA_START);

}

int eSystemConfirmStopStatus(void)
{
    /* 系统进入在未来时间里，无任务超时唤醒，可根据用户选择系统停止，或者系统定时唤醒(100ms) */
    //1:Endless Sleep
    //0:100 ms wakeup
    /* log_info("100ms wakeup"); */
    return 1;
}

__attribute__((used)) int *__errno()
{
    static int err;
    return &err;
}

#if APP_SWITCH_MODE_EN
static struct intent cur_app_it;//record current runing app
#endif

static void main_app_get_name(struct intent *it)
{
#if APP_SWITCH_MODE_EN
    if (cur_app_it.name != NULL) {
        memcpy(it, &cur_app_it, sizeof(struct intent));
        return;
    }
#endif

    init_intent(it);
// 选择应用分支
#if CONFIG_APP_LE_TRANS
    it->name = "le_trans";
    it->action = ACTION_LE_TRANS_MAIN;

#elif CONFIG_APP_DONGLE
    it->name = "dongle";
    it->action = ACTION_DONGLE_MAIN;

#elif CONFIG_APP_IDLE
    it->name = "idle";
    it->action = ACTION_IDLE_MAIN;

#elif CONFIG_APP_NONCONN_24G
    it->name = "nonconn_24g";
    it->action = ACTION_NOCONN_24G_MAIN;

#elif CONFIG_APP_MULTI
    it->name = "multi_conn";
    it->action = ACTION_MULTI_MAIN;

#elif CONFIG_APP_AT_CHAR_COM
    it->name = "at_com";
    it->action = ACTION_AT_COM_MAIN;

#elif CONFIG_APP_CUSTOM_DB_UPDATE
    it->name = "custom_update";
    it->action = ACTION_CUSTOM_UPDATE_MAIN;

#elif CONFIG_APP_FINDMY
    it->name = "findmy";
    it->action = ACTION_FINDMY_MAIN;

#elif CONFIG_APP_FAST_BOOT_SOFF
    it->name = "fast_boot_soff";
    it->action = ACTION_FAST_BOOT_SOFF_MAIN;

#elif CONFIG_APP_GOOGLE_FHN
    it->name = "google_fhn";
    it->action = ACTION_GOOGLE_FHN_MAIN;

#elif CONFIG_APP_FMY_FHN_DUAL
    it->name = "fmy_fhn_dual";
    it->action = ACTION_FMY_FHN_DUAL_MAIN;

#else
    ASSERT(0, "no app!!!");
#endif

}


static void main_app_switch_next(struct intent *it, u8 next_app)
{
    init_intent(it);

    //示例只修改findmy和google fhn切换例子,其他app参考移植
    switch (next_app) {
#if CONFIG_APP_SWITCH_MODE
    case 0:
#if(CONFIG_APP_LE_TRANS)
        it->name = "le_trans";
        it->action = ACTION_LE_TRANS_MAIN;
#endif
        break;

    case 1:
#if(CONFIG_APP_IDLE)
        it->name = "idle";
        it->action = ACTION_IDLE_MAIN;
#endif
        break;

#else

    case 0:
#if CONFIG_APP_FINDMY
        it->name = "findmy";
        it->action = ACTION_FINDMY_MAIN;
#endif
        break;

    case 1:
#if CONFIG_APP_GOOGLE_FHN
        it->name = "google_fhn";
        it->action = ACTION_GOOGLE_FHN_MAIN;
#endif
        break;
#endif

    default:
        break;

    }
    ASSERT(it->name != NULL, "need modify apps switch")
    log_info("%s,name: %s", __FUNCTION__, it->name);
}


static struct application *main_application_operation_state(struct application *app, enum app_state state)
{
    struct intent it;
    const struct  application *dev = NULL;

#if APP_SWITCH_MODE_EN
    u8 next_app = 0;
    syscfg_read(CFG_LAST_SW_APP_ID, (uint8_t *)&next_app, sizeof(next_app));
    next_app = next_app % APP_SWITCH_APP_CNT;
start_next_app:
    main_app_switch_next(&it, next_app);

    log_info("switch mode run app>>> %s", it.name);
    log_info("%s,%s", __DATE__, __TIME__);
    cur_app_it.name = NULL;//clean
    list_for_each_app_main(dev) {
        if (memcmp(dev->name, it.name, strlen(it.name)) == 0) {
            if (dev->ops) {
                //record app id
                syscfg_write(CFG_LAST_SW_APP_ID, (uint8_t *)&next_app, sizeof(next_app));
                memcpy(&cur_app_it, &it, sizeof(struct intent));
                dev->ops->state_machine(app, state, &it);
                dev->ops->state_machine(app, APP_STA_DESTROY, &it);
                break;
            }
        }
    }
    if (cur_app_it.name != NULL) {
        next_app = (next_app + 1) % APP_SWITCH_APP_CNT;
        goto start_next_app;
    }
    log_info("no app run");

#else

    main_app_get_name(&it);

    log_info("run app>>> %s", it.name);
    log_info("%s,%s", __DATE__, __TIME__);

    list_for_each_app_main(dev) {
        if (memcmp(dev->name, it.name, strlen(it.name)) == 0) {
            if (dev->ops) {
                dev->ops->state_machine(app, state, &it);
            }
        } else {
            log_info("no app run");
        }
    }
#endif

    return NULL;
}

void main_sys_event_msg_handle(int *msg)
{
    // putchar('$');
    struct sys_event *event_ptr = (struct sys_event *)msg[1];
    const struct application_operation *ops_ptr = (const struct application_operation *)msg[2];
    ops_ptr->event_handler(NULL, event_ptr);
    event_pool_free(event_ptr);
}


struct application *main_application_operation_event(struct application *app, struct sys_event *event)
{
    struct intent it;
    const struct application *dev = NULL;

#if APP_SWITCH_MODE_EN
    memcpy(&it, &cur_app_it, sizeof(struct intent));
#else
    main_app_get_name(&it);
#endif

    list_for_each_app_main(dev) {
        if (memcmp(dev->name, it.name, strlen(it.name)) == 0) {
            if (dev->ops) {
                post_msg(3, MSG_TYPE_EVENT, event, dev->ops);
                /* dev->ops->event_handler(app, event); */
            } else {
                log_info("no event run");
            }
        }
    }

    return NULL;
}


void bt_event_update_to_user(u8 *addr, u32 type, u8 event, u32 value)
{
//    log_info("bt_event_update_to_user type:%d\n", type);
    struct sys_event *e = event_pool_alloc();
    if (e == NULL) {
        log_info("Memory allocation failed for sys_event");
        return;
    }
    e->type = SYS_BT_EVENT;
    if (addr != NULL) {
        memcpy(e->u.bt.args, addr, 6);
    }
    e->arg  = (void *)type;
    e->u.bt.event = event;
    e->u.bt.value = value;

    main_application_operation_event(NULL, e);
}

int dev_post_event_to_user(u8 event, int value)
{
    log_info("post_event_to_user: %02x,%02x,%02x");
    struct sys_event *e = event_pool_alloc();
    if (e == NULL) {
        return -1;
    }

    e->type = SYS_DEVICE_EVENT;
    e->arg  = (void *)DEVICE_EVENT_FROM_POWER;
    e->u.dev.event = event;
    e->u.dev.value = value;
    main_application_operation_event(NULL, e);
    return 0;
}

