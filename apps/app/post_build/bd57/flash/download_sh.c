
#include "btcontroller_mode.h"

// *INDENT-OFF*
if [ -f $1.bin ];
then rm $1.bin;
fi
if [ -f $1_data.bin ];
then rm $1_data.bin;
fi
if [ -f $1_data1.bin ];
then rm $1_data1.bin;
fi
if [ -f $1.lst ];
then rm $1.lst;
fi

${OBJDUMP} -d -print-imm-hex -print-dbg $1.elf > $1.lst
${OBJSIZEDUMP} -lite -skip-zero -enable-dbg-info ${1}.elf | sort -k 4 -r >  ${1}.txt
${OBJCOPY} -O binary -j .app_code $1.elf  $1.bin
${OBJCOPY} -O binary -j .data $1.elf  data.bin
${OBJCOPY} -O binary -j .lowpower_overlay $1.elf  lowpower_overlay.bin
${OBJCOPY} -O binary -j .update_overlay $1.elf  update_overlay.bin
${OBJCOPY} -O binary -j .fmna_overlay $1.elf  fmna_overlay.bin
${OBJCOPY} -O binary -j .dut_overlay $1.elf  dut_overlay.bin
${OBJDUMP} -section-headers  $1.elf > segment_list.txt
cat $1.bin data.bin lowpower_overlay.bin update_overlay.bin fmna_overlay.bin dut_overlay.bin > app.bin

cat segment_list.txt

/opt/utils/report_segment_usage --sdk_path ${ROOT} --tbl_file  ${1}.txt --seg_file segment_list.txt --map_file app.map --module_depth "{\"apps\":3}"
rm segment_list.txt

/* #include "app_config.h" */
//host-client -project ${NICKNAME} -mode flash_debug -f app.bin $1.elf isd_config.ini uboot.boot bd49loader.bin
/* host-client -project ${NICKNAME} -mode flash_debug -f app.bin $1.elf uboot.boot uboot.boot_debug bd49loader.bin  bd49loader.uart */

/* host-client -project ${NICKNAME} -mode flash_debug -f app.bin $1.elf ota*.bin isd_config.ini *.boot *.boot_debug flash_params.bin */

//host-client -project ${NICKNAME} -mode flash_debug -f app.bin $1.elf uboot.boot

//服务器下载修改要同步到windows download_bat.c
#if (CONFIG_BLE_VADV_EN || (CONFIG_BT_MODE==BT_FCC))
echo use cmac_vadv.bin
cp ./cmac/cmac_vadv.bin  ./cmac.bin
#elif (CONFIG_BLE_CS_EN)
echo use cmac_cs.bin
cp ./cmac/cmac_cs.bin  ./cmac.bin
#elif (CONFIG_BLE_HRATE_FEATURE & CONFIG_BLE_HRATE_8K)
echo use cmac_8k.bin
cp ./cmac/cmac_8k.bin  ./cmac.bin
#else
echo use cmac_nor.bin
cp ./cmac/cmac_nor.bin  ./cmac.bin
#endif

host-client -project ${NICKNAME} -mode flash_debug -f app.bin $1.elf isd_config.ini uboot*.* ota*.* cmac.bin *loader.bin
