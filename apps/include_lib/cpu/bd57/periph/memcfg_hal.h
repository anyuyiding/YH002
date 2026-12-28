#ifndef __MEMCFG_HAL_H__
#define __MEMCFG_HAL_H__

typedef struct {
    __RW __u32 MCFG_RF1P;
    __RW __u32 MCFG_RF2P;
    __RW __u32 MCFG_RM1P;
    __RW __u32 MCFG_RM2P;
    __RW __u32 MCFG_VROM;
    __RW __u32 MPWR_VROM;
} JL_HMEMCFG_TypeDef;

typedef struct {
    __RW __u32 MCFG_RF1P;
    __RW __u32 MCFG_RF2P;
    __RW __u32 MCFG_RM1P;
    __RW __u32 MCFG_RM2P;
    __RW __u32 MCFG_VROM;
    __RW __u32 MPWR_VROM;
} JL_WL_MEMCFG_TypeDef;

typedef struct {
    __RW __u32 CON;
    __RW __u32 BEG;
    __RW __u32 END;
    __RW __u32 OFFSET;
} JL_APPMMU_TypeDef;

typedef struct {
    __RW __u32 MBISTPG_CTL ;
    __RO __u32 MBISTPG_SO  ;
    __RO __u32 MBISTPG_GO  ;
    __RO __u32 MBISTPG_DONE;
    __RW __u32 MBISTPG_SEL ;
} JL_MTAP_TypeDef;



#endif

