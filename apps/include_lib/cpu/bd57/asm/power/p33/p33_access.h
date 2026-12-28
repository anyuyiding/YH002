#ifndef __P33_ACCESS_H__
#define __P33_ACCESS_H__

//
//
//					for p33 access
//
//
//
/**************************************************************/

#define p33_xor_1byte(addr, data0)      (*((volatile u8 *)&addr + 0x300*8)  = data0);   asm volatile ("csync")
#define p33_or_1byte(addr, data0)       (*((volatile u8 *)&addr + 0x200*8)  = data0);   asm volatile ("csync")
#define p33_and_1byte(addr, data0)      (*((volatile u8 *)&addr + 0x100*8)  = data0);   asm volatile ("csync")
#define p33_tx_1byte(addr, data0)       (*((volatile u8 *)&addr )           = data0);   asm volatile ("csync")
#define p33_rx_1byte(addr)               *((volatile u8 *)&addr )

#define P33_CON_SET(sfr, start, len, data)  local_irq_disable(); \
											(sfr = (sfr & ~((~(0xffffffff << (len))) << (start))) | \
	 										(((data) & (~(0xffffffff << (len)))) << (start))); \
											local_irq_enable()

#define P33_CON_GET(sfr)    (sfr)

#if 1

#define p33_fast_access(reg, data, en)           \
{ 												 \
    if (en) {                                    \
		p33_or_1byte(reg, (data));               \
    } else {                                     \
		p33_and_1byte(reg, (u8)~(data));         \
    }                                            \
}

#else

#define p33_fast_access(reg, data, en)         \
{                                              \
	if (en) {                                  \
       	reg |= (data);                         \
	} else {                                   \
		reg &= ~(data);                        \
    }                                          \
}

#endif









#endif
