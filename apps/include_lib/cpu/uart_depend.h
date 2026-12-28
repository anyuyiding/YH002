#ifndef _UART_DEPEND_H
#define _UART_DEPEND_H



static inline u32 ut_get_jiffies(void)
{
#if 1
    return jiffies;
#endif
#if 0
    return Jtime_updata_jiffies();
#endif
}

static inline u32 ut_msecs_to_jiffies(u32 msecs)
{
    if (msecs >= 10) {
        msecs /= 10;
    } else if (msecs) {
        msecs = 1;
    }
    return msecs;
}

#if CONFIG_ENABLE_UART_OS_SEM
typedef OS_SEM UT_Semaphore ;
static inline int UT_OSSemCreate(UT_Semaphore *sem, u32 count)
{
    return os_sem_create(sem, count);
}
static inline int UT_OSSemPost(UT_Semaphore *sem)
{
    return os_sem_post(sem);
}
static inline int UT_OSSemPend(UT_Semaphore *sem, u32 timeout)
{
    return os_sem_pend(sem, timeout);
}
static inline int UT_OSSemSet(UT_Semaphore *sem, u32 count)
{
    return os_sem_set(sem, count);
}
static inline int UT_OSSemClose(UT_Semaphore *sem, u32 block)
{
    return os_sem_del(sem, block);
}
static inline void ut_sleep()
{
    os_time_dly(1);
}

typedef OS_MUTEX UT_mutex;
static inline int UT_OSMutexCreate(UT_mutex *mutex)
{
    return os_mutex_create(mutex);
}
static inline int UT_OSMutexPost(UT_mutex *mutex)
{
    return os_mutex_post(mutex);
}
static inline int UT_OSMutexPend(UT_mutex *mutex, u32 timeout)
{
    return os_mutex_pend(mutex, timeout);
}
static inline int UT_OSMutexClose(UT_mutex *mutex, u32 block)
{
    return os_mutex_del(mutex, block);
}

#else

typedef volatile u8 UT_Semaphore;
extern void wdt_clear();
static inline int UT_OSSemCreate(UT_Semaphore *sem, u32 count)
{
    *sem = count;
    return 0;
}
static inline int UT_OSSemPost(UT_Semaphore *sem)
{
    (*sem)++;
    return 0;
}
static inline int UT_OSSemPend(UT_Semaphore *sem, u32 timeout)
{
    timeout = ut_msecs_to_jiffies(timeout);
    u32 _timeout = timeout + ut_get_jiffies();
    while (1) {
        if (*sem) {
            (*sem) --;
            break;
        }
        if ((timeout != 0) && time_before(_timeout, ut_get_jiffies())) {
            return -1;
        }
        wdt_clear();
    }
    return 0;
}
static inline int UT_OSSemSet(UT_Semaphore *sem, u32 count)
{
    *sem = count;
    return 0;
}
static inline int UT_OSSemClose(UT_Semaphore *sem, u32 block)
{

    return 0;
}
static inline void ut_sleep()
{
    wdt_clear();
}

typedef volatile u8 UT_mutex;
static inline int UT_OSMutexCreate(UT_mutex *mutex)
{
    *mutex = 1;
    return 0;
}
static inline int UT_OSMutexPost(UT_mutex *mutex)
{
    (*mutex) = 1;
    return 0;
}
static inline int UT_OSMutexPend(UT_mutex *mutex, u32 timeout)
{
    timeout = ut_msecs_to_jiffies(timeout);
    u32 _timeout = timeout + ut_get_jiffies();
    while (1) {
        if (*mutex) {
            (*mutex) = 0;
            break;
        }
        if ((timeout != 0) && time_before(_timeout, ut_get_jiffies())) {
            return -1;
        }
        wdt_clear();
        asm("idle");
    }
    return 0;
}
static inline int UT_OSMutexClose(UT_mutex *mutex, u32 block)
{
    return 0;
}
#endif


#endif

