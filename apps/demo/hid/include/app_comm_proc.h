#ifndef _APP_COMM_PROC_H_
#define _APP_COMM_PROC_H_

#include "typedef.h"

extern void sys_power_down(u32 usec);
extern void wdt_clear(void);
extern void IcuFlushinvAll(void);
extern void sleep_set_exit_call_api(void *call_api);
extern void sleep_set_enter_call_api(void *call_api);
int app_comm_process_handler(int *msg);

#endif    //
