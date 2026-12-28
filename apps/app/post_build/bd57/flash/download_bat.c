// *INDENT-OFF*
/* #include "app_config.h" */
#include "btcontroller_mode.h"

set ELF_NAME=%1%
cd /d %~dp0

set OBJDUMP=C:\JL\pi32\bin\llvm-objdump.exe
set OBJCOPY=C:\JL\pi32\bin\llvm-objcopy.exe

%OBJDUMP% -d -print-imm-hex -print-dbg %ELF_NAME%.elf > %ELF_NAME%.lst
%OBJCOPY% -O binary -j .app_code %ELF_NAME%.elf %ELF_NAME%.bin
%OBJCOPY% -O binary -j .data %ELF_NAME%.elf data.bin
%OBJCOPY% -O binary -j .lowpower_overlay %ELF_NAME%.elf lowpower_overlay.bin
%OBJCOPY% -O binary -j .update_overlay %ELF_NAME%.elf update_overlay.bin
%OBJCOPY% -O binary -j .fmna_overlay %ELF_NAME%.elf fmna_overlay.bin
%OBJCOPY% -O binary -j .dut_overlay %ELF_NAME%.elf dut_overlay.bin
%OBJDUMP% -section-headers %ELF_NAME%.elf
copy /b %ELF_NAME%.bin+data.bin+lowpower_overlay.bin+update_overlay.bin+fmna_overlay.bin+dut_overlay.bin app.bin

#if (CONFIG_BLE_VADV_EN || (CONFIG_BT_MODE==BT_FCC))
@echo use cmac_vadv.bin
copy/y .\cmac\cmac_vadv.bin  .\cmac.bin
#elif (CONFIG_BLE_CS_EN)
@echo use cmac_cs.bin
copy/y .\cmac\cmac_cs.bin  .\cmac.bin
#elif (CONFIG_BLE_HRATE_FEATURE & CONFIG_BLE_HRATE_8K)
@echo use cmac_8k.bin
copy/y .\cmac\cmac_8k.bin  .\cmac.bin
#else
@echo use cmac_nor.bin
copy/y .\cmac\cmac_nor.bin  .\cmac.bin
#endif


@echo *******************************************************************************************************
@echo 			                BD57 flash
@echo *******************************************************************************************************
@echo % date %
cd / d % ~dp0

//isd_download.exe -tonorflash -dev bd57 -boot 0x7f01000 -div8 -wait 300 -uboot uboot.boot -app app.bin -res cfg_tool.bin
isd_download.exe -tonorflash -dev bd57 -div8 -wait 300 -uboot uboot.boot -app app.bin -res cfg_tool.bin cmac.bin -output-ufw update.ufw -ckey ac33n.ckey

::ufw_maker.exe -fw_to_ufw jl_isd.fw
::copy jl_isd.ufw update.ufw
::del jl_isd.ufw

::-format all
@REM 常用命令说明
@rem - format vm        // 擦除VM 区域
@rem - format all       // 擦除所有
@rem - reboot 500       // reset chip, valid in JTAG debug

ping / n 2 127.1 > null
IF EXIST null del null


