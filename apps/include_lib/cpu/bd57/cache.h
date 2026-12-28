#ifndef __Q32DSP_DCACHE__
#define __Q32DSP_DCACHE__

#include "icache.h"
#include "rocache.h"

//#include "generic/typedef.h"

typedef struct __cache_info {
    unsigned int cache_type;		// 0:icache; 1:dcache
    unsigned int cpu_id;
    unsigned int efficiency;
} CACHE_INFO;


// #define WAIT_DCACHE_IDLE    do {DcuWaitIdle();} while(0);
// #define WAIT_ICACHE_IDLE    do {IcuWaitIdle();} while(0);
//#define WAIT_DCACHE_IDLE    do{asm volatile("csync"); while(!(JL_DCU->CON & BIT(31)));} while(0);

#endif

