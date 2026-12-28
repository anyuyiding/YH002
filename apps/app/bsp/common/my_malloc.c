

#pragma bss_seg(".malloc.data.bss")
#pragma data_seg(".malloc.data")
#pragma const_seg(".malloc.text.const")
#pragma code_seg(".malloc.text")
#pragma str_literal_override(".malloc.text.const")

#include "app_config.h"
#include "my_malloc.h"

#define LOG_TAG_CONST       MALLOC
#define LOG_TAG             "[malloc]"
#include "log.h"
#define LOG_ERROR_ENABLE
#define LOG_DEBUG_ENABLE
#define LOG_INFO_ENABLE
/* #define LOG_DUMP_ENABLE */
#define LOG_CLI_ENABLE
#include "bt_log.h"


/* void *pvPortMalloc( size_t xWantedSize ) */
/* u32 example(u32 dat) */
/* { */
/* if (dat & 0x80) { */
/* dat += 1; */
/* } else { */
/* dat <<= 1; */
/* } */
/* return dat; */
/* } */
static int call_malloc_rets;
static u16 malloc_min_size;
const u16 configHEAP_BEST_SIZE = 100;
void mem_printf(void);
bool cpu_run_is_irq_mode(void);

void *my_malloc(u32 size, mm_type xType)
{
    if (size == 0) {
        return NULL;
    }
    u32 rets;
    __asm__ volatile("%0 = rets" : "=r"(rets));

#if MY_MALLOC_SELECT
    void *res;

    /* return pvPortMalloc(size); */

#if (MALLOC_DEBUG_LOG_EN == 1)
    res =  pvPortMalloc(size, rets);
#else
    res =  pvPortMalloc(size, xType);
#endif

    if (NULL != res) {
        log_debug("malloc: addr= %08x, size= %04x,type= %02x,rets= %08x", (u32)res, size, xType, rets);
        memset(res, 0, size);
#if MALLOC_INFO_PRINTF
        mem_malloc_info_printf((u32)res, size, xType);
        mem_printf();
#endif
    } else {
#if MALLOC_INFO_PRINTF
        mem_printf();
#endif
        log_error("malloc fail!!!");

#ifdef CONFIG_DEBUG_ENABLE
        vPortfreeBlockDump();
        vPortBlockDump();
#endif

        ASSERT(0, "my_malloc null(free:0x%x), need 0x%x,type 0x%x\n,rets %08x,%08x", my_get_free_size(), size, xType, rets, call_malloc_rets);
    }

    log_debug("m-free_size= %04x,%d", my_get_free_size(), cpu_run_is_irq_mode());

#ifdef CONFIG_DEBUG_ENABLE
    int cur_free = my_get_free_size();
    if (cur_free  <  malloc_min_size) {
        malloc_min_size = cur_free;
    }
#endif

    return res;
#else
    return __bt_malloc(size);
#endif
}

void *my_calloc(size_t n, size_t size)
{
    return my_malloc(n * size, MM_NONE);
}

void *my_free(void *pv)
{
#if MY_MALLOC_SELECT
    if (NULL != pv) {
        u32 rets;
        __asm__ volatile("%0 = rets" : "=r"(rets));
        log_debug("free: %08x,rets= %08x", (u32)pv, rets);

        vPortFree(pv);
#if MALLOC_INFO_PRINTF
        mem_free_info_printf((u32)pv);
#endif
    }
#else
    __bt_free(pv);
#endif
    log_debug("f-free_size= %04x,%d", my_get_free_size(), cpu_run_is_irq_mode());
    return NULL;
}

void *my_zalloc(u32 size)
{
    u32 rets;
    __asm__ volatile("%0 = rets" : "=r"(rets));
    call_malloc_rets = rets;

    void *ptr = my_malloc(size, 0);
    if (ptr) {
        memset(ptr, 0, size);
    }
    call_malloc_rets = 0;
    return ptr;
}

void *my_malloc0(u32 size)
{
    u32 rets;
    __asm__ volatile("%0 = rets" : "=r"(rets));
    call_malloc_rets = rets;

    void *ptr = my_malloc(size, 0);
    call_malloc_rets = 0;
    return ptr;
}


int my_get_free_size(void)
{
#if MY_MALLOC_SELECT
    return xPortGetFreeHeapSize();
#else
    return __bt_get_free_size();
#endif
}

int my_get_free_min_size(void)
{
#ifdef CONFIG_DEBUG_ENABLE
    return malloc_min_size;
#else
    return -1;
#endif
}

void my_malloc_init(void)
{
#if MY_MALLOC_SELECT
    u32 len = (u32)&_free_end[0] - (u32)&_free_start[0];
    log_info("head_buf: size= %04x,range= %08x ~ %08x", len, (u32)&_free_start[0], (u32)&_free_end[0]);
    ASSERT(len >= 512, "my_malloc limit >=512");
    memset((void *)&_free_start[0], 0, len);
    vPortInit((void *)&_free_start[0], len);
#else
#endif

//修改放到btstack_init里面
//#if TCFG_USER_BLE_ENABLE
//    btctler_nv_memory_apply();//BT malloc放到my_malloc初始化
//#endif

#ifdef CONFIG_DEBUG_ENABLE
    malloc_min_size = 0xffff;
#endif
}

void xTaskResumeAll(void)
{
    ;
}


#if MALLOC_INFO_PRINTF

#define MAX_MALLOC_NUM  10
struct _mem_table {
    u32 addr;
    u32 size;
    u8  type;
    u8  active;
} _GNU_PACKED_;
static struct _mem_table mem_table[MAX_MALLOC_NUM] = {0};
static u8 mem_cnt = 0;

void mem_printf(void)
{
    log_debug("addr\t\tsize\ttype\tactive\tremain");
    for (int i = 0; i < mem_cnt; i++) {
        log_debug("0x%x\t0x%x\t%d\t%d\t0x%x", mem_table[i].addr, mem_table[i].size, mem_table[i].type, mem_table[i].active, ((u32)&_free_end[0] - mem_table[i].addr - mem_table[i].size));
    }
    log_char('\n');
}

void mem_malloc_info_printf(u32 addr, u32 size, mm_type xType)
{
    for (int i = 0; i < mem_cnt; i++) {
        if (addr == mem_table[i].addr) {
            mem_table[i].active += 1;
            return;
        }
    }
    mem_table[mem_cnt].addr = addr;
    mem_table[mem_cnt].size = size;
    mem_table[mem_cnt].type = xType;
    mem_table[mem_cnt].active += 1;
    mem_cnt++;
    if (mem_cnt > MAX_MALLOC_NUM) {
        log_debug("%s() %d\n", __func__, __LINE__);
        while (1);
    }
}

void mem_free_info_printf(u32 addr)
{
    for (int i = 0; i < mem_cnt; i++) {
        if (addr == mem_table[i].addr) {
            mem_table[i].active -= 1;
        }
    }
}
#endif
