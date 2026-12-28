#ifndef ___POWER_INTERFACE_H___
#define ___POWER_INTERFACE_H___

#include "asm/power_interface.h"

typedef enum {
    SLEEP_EN_TYPE_APP = 0,
    SLEEP_EN_TYPE_UART,
    SLEEP_EN_TYPE_DUAL_UPDATE,
    SLEEP_EN_TYPE_FMNA,
    SLEEP_EN_TYPE_DUT,
    SLEEP_EN_TYPE_RCSP,
    SLEEP_EN_TYPE_UPDATE,
    SLEEP_EN_TYPE_HW_BT,

} sleep_ctrl_type_e;


typedef enum {
    OVERLAY_OWNER_TYPE_PMU = 0,
    OVERLAY_OWNER_TYPE_UPDATE,
    OVERLAY_OWNER_TYPE_FMNA,
    OVERLAY_OWNER_TYPE_DUT,
    OVERLAY_OWNER_TYPE_HW_BT,
    //add new here

    OVERLAY_OWNER_TYPE_NULL = 0xff,
} overlay_owner_type_e;

void vPortSuppressTicksAndSleep(u32 usec);

//power_api.c
void sleep_overlay_set_destroy(overlay_owner_type_e owner);
bool sleep_overlay_owner_release(overlay_owner_type_e cur_owner);
u8 sleep_overlay_get_owner(void);
u8 sleep_overlay_is_idle(void);
void sleep_overlay_check_reload(void);
void sleep_run_check_enalbe(u8 enable, sleep_ctrl_type_e user_type);


#endif
