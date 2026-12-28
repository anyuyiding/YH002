#ifndef APP_MAIN_H
#define APP_MAIN_H

#include "list.h"
#include "event.h"
#include "app_config.h"

struct application_operation {
    int (*state_machine)(struct application *, enum app_state, struct intent *);
    int (*event_handler)(struct application *, struct sys_event *);
};

#define REGISTER_APPLICATION(ops) \
        const struct application ops SEC_USED(.app_main)

extern const struct application app_main_begin[];
extern const struct application app_main_end[];

#define list_for_each_app_main(p) \
    for (p = app_main_begin; p < app_main_end; p++)

#define init_intent(it) \
	do { \
		(it)->name = NULL; \
		(it)->action= 0; \
		(it)->data = NULL; \
		(it)->exdata = 0; \
	}while (0)


void app_main();
struct application *main_application_operation_event(struct application *app, struct sys_event *event);
void main_sys_event_msg_handle(int *msg);
int dev_post_event_to_user(u8 event, int value);

#endif
