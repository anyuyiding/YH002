
#ifndef __BD57__
#define __BD57__

//===============================================================================//
//
//      sfr define
//
//===============================================================================//

#define hs_base            0x7ce0000
#define ls_base            0x7cd0000
//  #define as_base            0x7c10000
#define wl_base            0x7c00000

#define __RW               volatile       // read write
#define __RO               volatile const // only read
#define __WO               volatile       // only write

#define __u8               unsigned int   // u8  to u32 special for struct
#define __u16              unsigned int   // u16 to u32 special for struct
#define __u32              unsigned int

#define __s8(x)            char(x); char(reserved_1_##x); char(reserved_2_##x); char(reserved_3_##x)
#define __s16(x)           short(x); short(reserved_1_##x)
#define __s32(x)           int(x)

#define map_adr(grp, adr)     ((64 * grp + adr) * 4)  // grp(0x0-0xff), adr(0x0-0x3f)
#define hs_map_adr(grp, adr)  (hs_base + map_adr(grp, adr))
#define ls_map_adr(grp, adr)  (ls_base + map_adr(grp, adr))
#define as_map_adr(grp, adr)  (as_base + map_adr(grp, adr))

//===============================================================================//
//
//      typedef header file include
//
//===============================================================================//
#include "bd57_periph.h"

//===============================================================================//
//
//      high speed sfr address define
//
//===============================================================================//
//.... 0x0000 - 0x00ff .... hemu
#define JL_HEMU         ((JL_HEMU_TypeDef       *)(hs_map_adr(0x00, 0x00)))
//.... 0x0100 - 0x01ff .... hmbist
// #define JL_HMBIST       ((JL_HMBIST_TypeDef *)(hs_map_adr(0x01, 0x00)))
//.... 0x0200 - 0x02ff .... hsbrst and clkclk
#define JL_HSBRST       ((JL_HSBRST_TypeDef     *)(hs_map_adr(0x02, 0x00)))
#define JL_HSBCLK       ((JL_HSBCLK_TypeDef     *)(hs_map_adr(0x02, 0x01)))
//.... 0x0300 - 0x03ff .... mode
#define JL_MODE         ((JL_MODE_TypeDef       *)(hs_map_adr(0x03, 0x00)))
//.... 0x0400 - 0x04ff .... jibc
typedef struct {
    __RW __u8  ID;
    __RW __u8  STATUS;
    __RW __u8  PASS;
    __RW __u8  TERMINAL;
    __WO __u32 EN ;
    __WO __u32 RADR ;
    __WO __u32 RDAT ;
    __WO __u32 WADR ;
    __WO __u32 WDAT ;
    __WO __u32 INIT ;
} JL_JIBC_TypeDef;
#define JL_JIBC         ((JL_JIBC_TypeDef       *)(hs_map_adr(0x04, 0x00)))
//.... 0x0500 - 0x05ff .... for sfc0
#define JL_SFC          ((JL_SFC_TypeDef        *)(hs_map_adr(0x05, 0x00)))
#define JL_SFCDEC       ((JL_SFCDEC_TypeDef     *)(hs_map_adr(0x05, 0x07)))
#define JL_BOOTMMU      ((JL_BOOTMMU_TypeDef    *)(hs_map_adr(0x05, 0x0e)))
//.... 0x0600 - 0x06ff .... for spi0
#define JL_SPI0         ((JL_SPI_TypeDef        *)(hs_map_adr(0x06, 0x00)))
//.... 0x0700 - 0x07ff .... for gpcrc
#define JL_GPCRC        ((JL_GPCRC_TypeDef      *)(hs_map_adr(0x07, 0x00)))
//.... 0x0800 - 0x08ff .... for src
#define JL_SRC          ((JL_SRC_TypeDef        *)(hs_map_adr(0x08, 0x00)))
//.... 0x0900 - 0x09ff .... for aes
#define JL_AES          ((JL_AES_TypeDef        *)(hs_map_adr(0x09, 0x00)))
//.... 0x0a00 - 0x0aff .... for cordic
#define JL_CORDIC       ((JL_CORDIC_TypeDef     *)(hs_map_adr(0x0a, 0x00)))
//.... 0x0b00 - 0x0bff .... for ???
//.... 0x0c00 - 0x0cff .... for eq
//.... 0x0d00 - 0x0dff .... for mtap
#define JL_MTAP         ((JL_MTAP_TypeDef       *)(hs_map_adr(0x0d, 0x00)))
//.... 0x0e00 - 0x0fff .... for wla lco_cnt tpm_con
#define JL_WLA          ((JL_WLA_TypeDef        *)(hs_map_adr(0x0e, 0x00)))
#define JL_LCO_CNT      ((JL_LCO_CNT_TypeDef    *)(hs_map_adr(0x0e, 0x33)))
#define JL_TPM          ((JL_TPM_TypeDef        *)(hs_map_adr(0x0e, 0x50)))
//#define JL_TPM          ((JL_TPM_TypeDef        *)(hs_map_adr(0x0f, 0x10)))
//.... 0x1000 - 0x10ff .... for portf
//.... 0x1100 - 0x11ff .... for sfc iomc
//.... 0x1200 - 0x12ff .... for hsbprp ???
//.... 0x1300 - 0x13ff .... for hsbprp ???
//.... 0x1400 - 0x14ff .... for hsbprp ???
//.... 0x1500 - 0x15ff .... for hsbprp ???
//.... 0x1600 - 0x16ff .... for hsbprp ???
//.... 0x1700 - 0x17ff .... for hsbprp ???
//.... 0x1800 - 0x18ff .... for hsbprp ???
//.... 0x1800 - 0x18ff .... for hsbprp ???
//.... 0x1900 - 0x19ff .... for hsbprp ???
//.... 0x1a00 - 0x1aff .... for hsbprp ???
//.... 0x1b00 - 0x1bff .... for hsbprp ???
//.... 0x1c00 - 0x1cff .... for hsbprp ???
//.... 0x1d00 - 0x1dff .... for hsbprp ???
//.... 0x1e00 - 0x1eff .... for hsbprp ???
//.... 0x1f00 - 0x1fff .... for hsbprp ???
//.... 0x2000 - 0x20ff .... for VDOCOM
//.... 0x2100 - 0x21ff .... for JPG
//.... 0x2200 - 0x22ff .... for ???
//.... 0x2300 - 0x23ff .... for ???
//.... 0x2400 - 0x24ff .... for ???
//.... 0x2500 - 0x25ff .... for ???
//===============================================================================/
//
//      low speed sfr address define
//
//===============================================================================//
//.... 0x0000 - 0x00ff ....  lemu
#define JL_LEMU         ((JL_LEMU_TypeDef       *)(ls_map_adr(0x00, 0x00)))
//.... 0x0100 - 0x01ff .... hsb memcfg
#define JL_PMU          ((JL_PMU_TypeDef        *)(ls_map_adr(0x01, 0x00)))
//.... 0x0200 - 0x02ff .... for clkctl
#define JL_LSBRST       ((JL_LSBRST_TypeDef     *)(ls_map_adr(0x02, 0x00)))
#define JL_LSBCLK       ((JL_LSBCLK_TypeDef     *)(ls_map_adr(0x02, 0x01)))
#define JL_LCO          ((JL_LCO_TypeDef        *)(ls_map_adr(0x02, 0x0f)))
#define JL_XOSC         ((JL_XOSC_TypeDef       *)(ls_map_adr(0x02, 0x15)))
#define JL_DPLL         ((JL_DPLL_TypeDef       *)(ls_map_adr(0x02, 0x1b)))
//.... 0x0300 - 0x03ff .... for efuse
//.... 0x0400 - 0x04ff .... for ???
#define JL_WWDG         ((JL_WWDG_TypeDef       *)(ls_map_adr(0x04, 0x00)))
//.... 0x0500 - 0x05ff .... for ???
#define JL_RAND         ((JL_RAND_TypeDef       *)(ls_map_adr(0x05, 0x00)))
//.... 0x0600 - 0x06ff .... for udma
#define JL_UDMA         ((JL_UDMA_TypeDef       *)(ls_map_adr(0x06, 0x00)))
#define JL_DMAGEN       ((JL_UDMA_TypeDef       *)(ls_map_adr(0x06, 0x00)))
//.... 0x0700 - 0x07ff .... for udma
//.... 0x0800 - 0x08ff .... for gptimer
#define JL_TIMER0       ((JL_GPTIMER_TypeDef    *)(ls_map_adr(0x08, 5*0)))
#define JL_TIMER1       ((JL_GPTIMER_TypeDef    *)(ls_map_adr(0x08, 5*1)))
#define JL_TIMER2       ((JL_GPTIMER_TypeDef    *)(ls_map_adr(0x08, 5*2)))
#define JL_TIMER3       ((JL_GPTIMER_TypeDef    *)(ls_map_adr(0x08, 5*3)))
//.... 0x0900 - 0x09ff .... for gpcnt
#define JL_GPCNT0       ((JL_GPCNT_TypeDef      *)(ls_map_adr(0x09, 0x00)))
#define JL_GPCNT1       ((JL_GPCNT_TypeDef      *)(ls_map_adr(0x09, 0x02)))
#define JL_GPCNT2       ((JL_GPCNT_TypeDef      *)(ls_map_adr(0x09, 0x04)))
//.... 0x0a00 - 0x0aff .... for ???
#define JL_PCNT         ((JL_PCNT_TypeDef       *)(ls_map_adr(0x0a, 0x00)))
//.... 0x0b00 - 0x0bff .... for ???
#define JL_ADC          ((JL_ADC_TypeDef        *)(ls_map_adr(0x0b, 0x00)))
//.... 0x0c00 - 0x0cff .... for ???
#define JL_SYSPLL       ((JL_SYSPLL_TypeDef     *)(ls_map_adr(0x0c, 0x00)))
//.... 0x0d00 - 0x0dff .... for ???
#define JL_WAKEUP       ((JL_WAKEUP_TypeDef     *)(ls_map_adr(0x0d, 0x00)))
//.... 0x0e00 - 0x0eff .... for ???
//.... 0x0f00 - 0x0fff .... for wl_uart(only in fpga)
#define JL_WL_UART      ((JL_UART_TypeDef       *)(ls_map_adr(0x0f, 0x00)))
//.... 0x1000 - 0x10ff .... for ???
#define JL_IIC0         ((JL_IIC_TypeDef        *)(ls_map_adr(0x10, 0x00)))
//.... 0x1100 - 0x11ff .... for ???
#define JL_SPI1         ((JL_SPI_TypeDef        *)(ls_map_adr(0x11, 0x00)))
//.... 0x1200 - 0x12ff .... for ???
#define JL_SPI2         ((JL_SPI_TypeDef        *)(ls_map_adr(0x12, 0x00)))
//.... 0x1300 - 0x13ff .... for ???
#define JL_UART0        ((JL_UART_TypeDef       *)(ls_map_adr(0x13, 0x00)))
//.... 0x1400 - 0x14ff .... for ???
#define JL_UART1        ((JL_UART_TypeDef       *)(ls_map_adr(0x14, 0x00)))
//.... 0x1500 - 0x15ff .... for ???
#define JL_UART2        ((JL_UART_TypeDef       *)(ls_map_adr(0x15, 0x00)))
//.... 0x1600 - 0x16ff .... for RPR_TIMER_TCRM
#define JL_TCRM         ((JL_TCRM_TypeDef       *)(ls_map_adr(0x16, 0x00)))
//.... 0x1700 - 0x17ff .... for ADV_TIMER0
#define JL_ADV_TIMER0   ((JL_ADV_TIMER_TypeDef  *)(ls_map_adr(0x17, 0x00)))
//.... 0x1800 - 0x18ff .... for ???
#define JL_PLED         ((JL_PLED_TypeDef       *)(ls_map_adr(0x18, 0x00)))
//.... 0x1900 - 0x19ff .... for ???
#define JL_LEDCK        ((JL_LEDCK_TypeDef      *)(ls_map_adr(0x19, 0x00)))
#define JL_LEDC0        ((JL_LEDC_TypeDef       *)(ls_map_adr(0x19, 0x01)))
#define JL_LEDC1        ((JL_LEDC_TypeDef       *)(ls_map_adr(0x19, 0x09)))
//.... 0x1a00 - 0x1aff .... for pled
#define JL_MCPWM        ((JL_MCPWM_TypeDef      *)(ls_map_adr(0x1a, 0x00)))
//.... 0x1b00 - 0x1bff .... for ???
#define JL_QDEC0        ((JL_QDEC_TypeDef       *)(ls_map_adr(0x1b, 0x00)))
//.... 0x1c00 - 0x1cff .... for ???
//.... 0x1d00 - 0x1dff .... for ???
//.... 0x1e00 - 0x1eff .... for ???
//.... 0x1f00 - 0x1fff .... for
//.... 0x2000 - 0x20ff .... for usb_sie
#define JL_USB_SIE      ((JL_USB_SIE_TypeDef    *)(ls_map_adr(0x20, 0x00)))
#define JL_USB_EP0      ((JL_USB_EP0_TypeDef    *)(ls_map_adr(0x20, 0x10)))
//.... 0x2100 - 0x21ff .... for usb_ep1
#define JL_USB_EP1      ((JL_USB_EP_TypeDef     *)(ls_map_adr(0x21, 0x10)))
//.... 0x2200 - 0x22ff .... for usb_ep2
#define JL_USB_EP2      ((JL_USB_EP_TypeDef     *)(ls_map_adr(0x22, 0x10)))
//.... 0x2300 - 0x23ff .... for usb_ep3
#define JL_USB_EP3      ((JL_USB_EP_TypeDef     *)(ls_map_adr(0x23, 0x10)))
//.... 0x2400 - 0x24ff .... for usb_ep4
#define JL_USB_EP4      ((JL_USB_EP_TypeDef     *)(ls_map_adr(0x24, 0x10)))
//.... 0x2500 - 0x25ff .... for ESPI CK
#define JL_USB          ((JL_USB_TypeDef        *)(ls_map_adr(0x25, 0x00)))
//.... 0x2600 - 0x26ff .... for ???
//.... 0x2700 - 0x2eff .... for crossbar, don't use
//.... 0x2f00 - 0x2fff .... for ???
#define JL_IOMC         ((JL_IOMC_TypeDef       *)(ls_map_adr(0x2f, 0x00)))
//.... 0x3000 - 0x30ff .... for porta
#define JL_PORTA        ((JL_PORT_TypeDef       *)(ls_map_adr(0x30, 0x00)))
//.... 0x3100 - 0x31ff .... for portb
#define JL_PORTB        ((JL_PORT_TypeDef       *)(ls_map_adr(0x31, 0x00)))
//.... 0x3200 - 0x32ff .... for portc
// #define JL_PORTC        ((JL_PORT_TypeDef       *)(ls_map_adr(0x32, 0x00)))
//.... 0x3300 - 0x33ff .... for portd
// #define JL_PORTD        ((JL_PORT_TypeDef       *)(ls_map_adr(0x33, 0x00)))
//.... 0x3400 - 0x34ff .... for porte
// #define JL_PORTE        ((JL_PORT_TypeDef       *)(ls_map_adr(0x34, 0x00)))
//.... 0x3500 - 0x35ff .... for port?
#define JL_PORTF        ((JL_PORT_TypeDef       *)(ls_map_adr(0x35, 0x00)))
//.... 0x3600 - 0x36ff .... for portg
//.... 0x3700 - 0x37ff .... for porth
//.... 0x3800 - 0x38ff .... for port?
//.... 0x3900 - 0x39ff .... for port?
//.... 0x3a00 - 0x3aff .... for port?
//.... 0x3b00 - 0x3bff .... for port?
//.... 0x3c00 - 0x3cff .... for port?
//.... 0x3d00 - 0x3dff .... for portp
#define JL_PORTP        ((JL_PORT_TypeDef       *)(ls_map_adr(0x3d, 0x00)))
//.... 0x3e00 - 0x3eff .... for portusb
#define JL_PORTUSB      ((JL_PORT_TypeDef       *)(ls_map_adr(0x3e, 0x00)))
//.... 0x3f00 - 0x3fff .... for ???
//.... 0x4000 - 0x40ff .... for ???
//.... 0x4100 - 0x41ff .... for ???
//.... 0x4200 - 0x42ff .... for ???
//.... 0x4300 - 0x43ff .... for ???


//===============================================================================//
//
//  wl_top
//
//===============================================================================//
#define JL_WL_MEMCFG_BASE          (wl_base + map_adr(0x00, 0x00))
#define JL_WL_MEMCFG               ((JL_WL_MEMCFG_TypeDef  *)JL_WL_MEMCFG_BASE)

typedef struct {
    __RW __u32 CON0;
} JL_WL_AUD_TypeDef;

#define JL_WL_AUD_BASE             (wl_base + map_adr(0x01, 0x00))
#define JL_WL_AUD                  ((JL_WL_AUD_TypeDef *)JL_WL_AUD_BASE)

typedef struct {
    __RW __u32 CON0;
    __RW __u32 CON3;
    __RW __u32 LOFC_CON;
    __RW __u32 LOFC_RES;
    __RW __u32 DBG_CON;
} JL_WL_TypeDef;

#define JL_WL_BASE                 (wl_base + map_adr(0x01, 0x01))
#define JL_WL                      ((JL_WL_TypeDef     *)JL_WL_BASE)

#define JL_WEMU_BASE                (wl_base + map_adr(0x10, 0x00))
#define JL_WEMU                     ((JL_WEMU_TypeDef    *)JL_WEMU_BASE)


#endif

