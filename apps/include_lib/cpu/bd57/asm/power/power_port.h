#ifndef __POWER_PORT_H__
#define __POWER_PORT_H__

//
//
//					FLASH PIN
//
//
//
//*****************************************************************************/
#define GET_SFC_PORT()		(JL_IOMC->SYS_IOMC1 & BIT(0))

////////////////////////////////////////////////////////////////////////////////
//#define		SPI0_PWR_A		IO_PORTD_04
#define		SPI0_CS_A		IO_PORTF_03
#define 	SPI0_CLK_A		IO_PORTF_01
#define 	SPI0_DO_D0_A	IO_PORTF_00
#define 	SPI0_DI_D1_A	IO_PORTF_02
#define 	SPI0_WP_D2_A	IO_PORTA_12
#define 	SPI0_HOLD_D3_A	IO_PORTA_11

////////////////////////////////////////////////////////////////////////////////
//#define		SPI0_PWR_A		IO_PORTD_04
#define		SPI0_CS_B		IO_PORTF_00
#define 	SPI0_CLK_B		IO_PORTF_02
#define 	SPI0_DO_D0_B	IO_PORTF_03
#define 	SPI0_DI_D1_B	IO_PORTF_01
#define 	SPI0_WP_D2_B	IO_PORTA_11
#define 	SPI0_HOLD_D3_B	IO_PORTA_12

////////////////////////////////////////////////////////////////////////////////

//
//
//					PSRAM
//
//
//
//*****************************************************************************/
#define		PSRAM_D0A		IO_PORTC_00
#define		PSRAM_D1A		IO_PORTC_02
#define		PSRAM_D2A		IO_PORTC_01
#define		PSRAM_D3A		IO_PORTA_12

#define		PINR_DEFAULT_IO IO_PORTA_11

#define		MCLR_PORT		IO_PORTA_00

#define		LVD_PORT		IO_PORTA_06

#define PORT_TABLE(arg)		u32 gpio_confi##arg[5] = {0xffff, 0xffff, 0xffff, 0xffff, 0xffff}

void port_protect(u32 *gpio_config, u32 gpio);

#define PORT_PROTECT(gpio)		port_protect(gpio_config, gpio)

void init_boot_rom();
u8 get_boot_rom();

void *__port_init(u32 arg);

#endif
