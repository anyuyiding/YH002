#include "OMSensor_manage.h"
#include "gpio.h"
#include "clock.h"
#include "app_config.h"
#include "stdlib.h"
#include "s202.h"
#include "sys_timer.h"
/* #include "iic_api.h" */
#include "spi.h"

#define USE_HW_SPI          1 // 是否R&W操作使用硬件SPI
#ifdef TCFG_OMSENSOR_ENABLE
#if TCFG_S202_EN

#define LOG_TAG         "[s202]"
#include "log.h"

#define CPI_600     600
#define CPI_800     800
#define CPI_1000    1000
#define CPI_1200    1200
#define CPI_1600    1600

#define CONFIG_CPI		0b111

static OMSENSOR_PLATFORM_DATA *pdata = NULL;
static u8 time_count = 0;
static const u8 timeout = 15;
static u8 configvalue = 0 ;
static u8 s202_init_flag; // 初始化时用软件iic，后续R&W操作使用硬件iic
static void uSecDelay(u8 len);
static void frameDelay();
static bool hal_pixart_init(OMSENSOR_PLATFORM_DATA *priv);
static bool  hal_pixart_readMotion(s16 *deltaX, s16 *deltaY);
static u8 hal_pixart_readRegister(u8 regAddress);
static void hal_pixart_writeRegister(u8 regAddress, u8 innData);
static u8 hal_pixart_read(void);
static void hal_pixart_write(u8 dataOut);
static void resync(void);
static u16 s202_set_cpi(u16 cpi);
static bool hal_pixart_resync(void);
static void hal_pixart_led_switch(u8 led_status);
static void get_overflow_status(u8 motion);
static void hal_pixart_info_dump(void);
static void hal_pixart_set_cpi_init(void);
extern void delay(u32 cnt);

static const u16 cpi_table[] = {
    CPI_600,  CPI_800, CPI_1000, CPI_1200, CPI_1600
};

//功能：超时计数
static void time_counter(void *priv)
{

    time_count++;
}

//功能：毫秒级延时
static void uSecDelay(u8 len)
{
    len += (len >> 1);
    while (len--);
}

// Approximately 2 mSec delay
static void frameDelay()
{
    u8 frameDel = 200;
    while (frameDel--) {
        uSecDelay(98);
    }
}

void hal_pixart_gpio_init(void)
{
    gpio_hw_set_die(IO_PORT_SPILT(pdata->OMSensor_sclk_io), 1);  //CLK output
    gpio_hw_set_dieh(IO_PORT_SPILT(pdata->OMSensor_sclk_io), 1);
    gpio_hw_set_direction(IO_PORT_SPILT(pdata->OMSensor_sclk_io), 0);

    gpio_hw_set_die(IO_PORT_SPILT(pdata->OMSensor_data_io), 1);         //SDIO output
    gpio_hw_set_dieh(IO_PORT_SPILT(pdata->OMSensor_data_io), 1);
    gpio_hw_set_direction(IO_PORT_SPILT(pdata->OMSensor_data_io), 0);

    gpio_set_mode(IO_PORT_SPILT(pdata->OMSensor_int_io), PORT_INPUT_PULLUP_10K);
    gpio_hw_set_output_value(IO_PORT_SPILT(pdata->OMSensor_sclk_io), 1);//SCLK is high

}

//功能：s202初始化
static void s202_init(void)
{
    hal_pixart_writeRegister(pixart_CONFIG_ADDR, 0x80);
    mdelay(10);
    hal_pixart_writeRegister(pixart_WP_ADDR, 0xc3);	//Unlock WP
    hal_pixart_writeRegister(pixart_DXDY_16BIT_ADDR, 0x01);//XY Switch 16Bit
    hal_pixart_writeRegister(pixart_WP_ADDR, 0x00);	//Lock WP
    hal_pixart_set_cpi_init();
}

#if USE_HW_SPI
void s202_spi_master_init(hw_spi_dev spi)
{
    struct spi_platform_data spix_p_data_test = {
        .port = {
            pdata->OMSensor_sclk_io, //clk any io
            pdata->OMSensor_data_io, //do any io
            0xff, //di any io
            0xff, //d2 any io
            0xff, //d3 any io
            0xff, //cs any io(主机不操作cs)
        },
        .role = SPI_ROLE_MASTER,
        .mode = SPI_MODE_UNIDIR_1BIT,//SPI_MODE_UNIDIR_2BIT,//SPI_MODE_BIDIR_1BIT,
        .bit_mode = SPI_FIRST_BIT_MSB,
        .cpol = 0,//clk level in idle state:0:low,  1:high
        .cpha = 0,//sampling edge:0:first,  1:second
        .ie_en = 0, //ie enbale:0:disable,  1:enable
        .irq_priority = 3,
        .spi_isr_callback = NULL,  //spi isr callback
        .clk  = 1000000L,
    };

    /* gpio_hw_set_output_value(IO_PORT_SPILT(TCFG_OPTICAL_SENSOR_CS_PORT), 1);    //cs is high */
//init
    int ret = spi_open(spi, &spix_p_data_test);
    if (ret < 0) {
        log_error("spi master init error(%d)!", ret);
    }

}
#endif

static bool hal_pixart_init(OMSENSOR_PLATFORM_DATA *priv)
{
    pdata = priv;
    //初始化GPIO
    hal_pixart_gpio_init();

    //初始化延时，确保初始化成功
    frameDelay();

    //初始化定时器，用以超时检查
    sys_s_hi_timer_add(NULL, time_counter, 20);

    //同步通信检查
    if (!hal_pixart_resync()) {
        goto _init_fail_;
    }

    s202_init(); //s202初始化
    hal_pixart_info_dump();
#if USE_HW_SPI
    s202_spi_master_init(HW_SPI1);
#endif

    s202_init_flag = 1;
    return true;

_init_fail_:
    log_info("optical sensor init fail!!!");
    return false;
}


//功能：检测传感器数据是否可读
static u8 hal_pixart_data_ready(void)
{
    return (!gpio_read(pdata->OMSensor_int_io));
}


//功能：光学感应器寄存器信息打印
static void hal_pixart_info_dump(void)
{
    log_info("Motion_Status    = 0x%x.\n", hal_pixart_readRegister(pixart_MOTION_ADDR));
    log_info("Opreation_Mode   = 0x%x.\n", hal_pixart_readRegister(pixart_OPMODE_ADDR));
    log_info("configuration    = 0x%x.\n", hal_pixart_readRegister(pixart_CONFIG_ADDR));
    log_info("Image_Quality    = 0x%x.\n", hal_pixart_readRegister(pixart_IMGQA_ADDR));
    log_info("Sleep1_Setting   = 0x%x.\n", hal_pixart_readRegister(pixart_SLP1_ADDR));
    log_info("Enter_Time       = 0x%x.\n", hal_pixart_readRegister(pixart_SLPETN_ADDR));
    log_info("Sleep2_Setting   = 0x%x.\n", hal_pixart_readRegister(pixart_SLP2_ADDR));
    log_info("DXDY_16BIT_ADDR  = 0x%x.\n", hal_pixart_readRegister(pixart_DXDY_16BIT_ADDR));
    log_info("CPI2_SET_ADDR    = 0x%x.\n", hal_pixart_readRegister(pixart_CPI2_SET_ADDR));
    log_info("\n");
}


//功能：查看传感器的睡眠状态
static u8 hal_pixart_status_dump(void)
{
    u8 reg = 0;
    u8 sleep = 0;
    /* reg = hal_pixart_readRegister(pixart_OPSTATE_ADDR); */

    if ((reg  & 0x07) == 0x06) {
        if (reg & BIT(3)) {
            sleep = 2;
        } else {
            sleep = 1;
        }
    }

    else {
        sleep = 0;
    }

    return sleep;
}

//功能：强制唤醒传感器
static void hal_pixart_force_wakeup(void)
{
    u8 reg = 0;

    /* reg = hal_pixart_readRegister(pixart_OPMODE_ADDR); */
    reg |= BIT(0);

    hal_pixart_writeRegister(pixart_WP_ADDR, 0x5a);	//Lock WP
    /* hal_pixart_writeRegister(pixart_OPMODE_ADDR, reg); */
    hal_pixart_writeRegister(pixart_WP_ADDR, 0x00);	//Lock WP
}

static void hal_pixart_led_switch(u8 led_status)
{
    u8 reg = 0;
    u8 ret = 0;

    ret = hal_pixart_readRegister(pixart_CONFIG_ADDR);
    if (led_status) {
        ret &= ~BIT(3);
        reg = 0x1b;
    } else {
        ret |= BIT(3);
        reg = 0x13;
    }

    hal_pixart_writeRegister(pixart_WP_ADDR, 0x5a);    // Lock WP
    hal_pixart_writeRegister(pixart_CONFIG_ADDR, ret);
    /* hal_pixart_writeRegister(pixart_POWER_DOWN_ADDR, reg); */
    hal_pixart_writeRegister(pixart_WP_ADDR, 0x00);    // Unlock WP
    log_info("config reg value: 0x%x", hal_pixart_readRegister(pixart_CONFIG_ADDR));
}

//功能：读数据
static bool hal_pixart_readMotion(s16 *deltaX, s16 *deltaY)
{
    u8 pid = 0, motion = 0, i = 0, tmp_X = 0, tmp_Y = 0;
    s16 deltaX_l = 0, deltaY_l = 0, deltaX_h = 0, deltaY_h = 0;

    //同步通信检查
    if (!hal_pixart_resync()) {
        goto _resync_fail_;
    }

    motion = hal_pixart_readRegister(pixart_MOTION_ADDR);
    uSecDelay(1);

    get_overflow_status(motion);

    if (motion & 0x80) {
        deltaX_l = hal_pixart_readRegister(pixart_DELTAX_ADDR);
        uSecDelay(1);
        deltaX_h = hal_pixart_readRegister(pixart_DELTAX_HI_ADDR);
        uSecDelay(1);

        deltaY_l = hal_pixart_readRegister(pixart_DELTAY_ADDR);
        uSecDelay(1);
        deltaY_h = hal_pixart_readRegister(pixart_DELTAY_HI_ADDR);
        uSecDelay(1);

    }
    *deltaX = (deltaX_h << 8) | deltaX_l;
    *deltaY = (deltaY_h << 8) | deltaY_l;
//s202空闲状态sdio引脚为低电平，读取数据后芯片sdio引脚为上拉输入，有额外电流消耗
    gpio_set_mode(IO_PORT_SPILT(pdata->OMSensor_data_io), PORT_INPUT_PULLDOWN_10K);

    return true;

_resync_fail_:
    log_error("optical sensor resync fail!!!");
    return false;
}

static u8 hal_pixart_readRegister(u8 regAddress)
{
    u8 returnVal = 0;

    hal_pixart_write(regAddress);			//Read address
    returnVal = hal_pixart_read();		//Read data

    return (returnVal);
}


static void hal_pixart_writeRegister(u8 regAddress, u8 innData)
{
    u8 time = 0;

    time = time_count;

    do {	//Ensure write setting correct
        hal_pixart_write(pixart_WRITE | regAddress);  //Write address
        hal_pixart_write(innData);
        if (abs(time - time_count) >= timeout) { //写操作超时
            log_info("optical sensor writting timeout!!!");
            break;
        }
    } while (hal_pixart_readRegister(regAddress) != innData);
}

static bool  hal_pixart_resync(void)
{
    u8 time = 0;

    time = time_count;


    while (hal_pixart_readRegister(pixart_PID0_ADDR) != 0x30 && hal_pixart_readRegister(pixart_PID0_ADDR) != 0xD1) {	//Make sure SPI is sync
        log_debug("snesor Id :%x", hal_pixart_readRegister(pixart_PID0_ADDR));
        uSecDelay(10);
        resync();

        if (abs(time - time_count) >= timeout) { //信号同步超时
            log_info("optical sensor resync fail!!!");
            return false;
        }
    }
    return true;
}

static u8 hal_pixart_read(void)
{
#if USE_HW_SPI
    if (s202_init_flag) {
        return spi_recv_byte(HW_SPI1, NULL);
    } else {
#endif
        u8 returnVal = 0;
        u8 bitCnt = 0;

        /*SDIO在SCLK处于下降沿时被sensor修改，在SCLK处于上升沿时被controller读取*/
        OS_ENTER_CRITICAL();

        gpio_hw_set_direction(IO_PORT_SPILT(pdata->OMSensor_data_io), 1);  //SDIO, as input
        gpio_hw_set_pull_up(IO_PORT_SPILT(pdata->OMSensor_data_io), 1);
        gpio_hw_set_pull_down(IO_PORT_SPILT(pdata->OMSensor_data_io), 0);

        for (bitCnt = 8; bitCnt != 0; bitCnt--) { /* Read 8 bits MSB...LSB */
            //new spi ~760khz(21 cycles)
            gpio_hw_set_output_value(IO_PORT_SPILT(pdata->OMSensor_sclk_io), 0);    //SCLK is low, 3 cycles
            /* gpio_hw_set_output_value(IO_PORT_SPILT(pdata->OMSensor_sclk_io), 0); //3 cycles */

            returnVal <<= 1;	                                  //Shift read data, 5 cycles
#ifdef CONFIG_CPU_BD47
            delay(1);                                             //3 cycles
#endif
            gpio_hw_set_output_value(IO_PORT_SPILT(pdata->OMSensor_sclk_io), 1);    //SCLK is high, 3 cycles

            if (gpio_hw_read(pdata->OMSensor_data_io)) {             //JNB 4 cycles
                returnVal |= 0x01;	                              //DJNZ 3 cycles; if SDIO, plus 4 cycles
            }
#ifdef CONFIG_CPU_BD47
            delay(1);
#endif
        }

        OS_EXIT_CRITICAL();
        return (returnVal);
#if USE_HW_SPI
    }
#endif
}

static void hal_pixart_write(u8 dataOut)
{
#if USE_HW_SPI
    if (s202_init_flag) {
        spi_send_byte(HW_SPI1, dataOut);
    } else {
#endif
        u8 bitCnt = 0;

        OS_ENTER_CRITICAL();
        /*SDIO在SCLK处于下降沿时被controller修改，在SCLK处于上升沿时被sensor读取*/
        gpio_hw_set_direction(IO_PORT_SPILT(pdata->OMSensor_data_io), 0);              //SDIO, as output

        for (bitCnt = 8; bitCnt != 0; bitCnt--) {               /* Read 8 bits MSB...LSB */
            //new spi ~730khz(22 cycles)
            gpio_hw_set_output_value(IO_PORT_SPILT(pdata->OMSensor_sclk_io), 0);		//SCLK is low, 3 cycles
#ifdef CONFIG_CPU_BD47
            delay(1);
#endif

            if (dataOut & 0x80) {	//JNB 4 cycles
                gpio_hw_set_output_value(IO_PORT_SPILT(pdata->OMSensor_data_io), 1);    //SDIO is high, 3 cycles; plus SJMP 4 cycles
            } else {
                gpio_hw_set_output_value(IO_PORT_SPILT(pdata->OMSensor_data_io), 0);    //SDIO is low, 3 cycles
            }

            gpio_hw_set_output_value(IO_PORT_SPILT(pdata->OMSensor_sclk_io), 1);		//SCLK is high, 3 cycles
#ifdef CONFIG_CPU_BD47
            delay(1);
#endif

            dataOut <<= 1;		                                    //Shift write data, 5 cycles; plus DJNZ 3 cycles
        }

        gpio_hw_set_direction(IO_PORT_SPILT(pdata->OMSensor_data_io), 1);		        //SDIO, as input

        OS_EXIT_CRITICAL();
#if USE_HW_SPI
    }
#endif

}

static void resync(void)
{
    gpio_hw_set_output_value(IO_PORT_SPILT(pdata->OMSensor_sclk_io), 0);    //SCLK is low
    udelay(10);

    gpio_hw_set_output_value(IO_PORT_SPILT(pdata->OMSensor_sclk_io), 1);    //SCLK is high
    mdelay(5);

    gpio_hw_set_output_value(IO_PORT_SPILT(pdata->OMSensor_sclk_io), 0);    //SCLK is low
}

static void hal_pixart_set_cpi_init(void)
{
    u8 check_flag;
    u16 dst_cpi;
    u8 reg, i;
    int ret;
    ret = syscfg_read(CFG_MOUSE_CPI_ADDR, &dst_cpi, 2);
    if (ret != 2) {
        log_debug("mouse dpi null\n");
        dst_cpi =  CPI_1000;
    }

    for (i = 0; i < ARRAY_SIZE(cpi_table); i++) {
        if (dst_cpi == cpi_table[i]) {
            check_flag = 1;
            break;
        }
    }
    if (!check_flag) {
        dst_cpi = cpi_table[2];     //default 1000
        syscfg_write(CFG_MOUSE_CPI_ADDR, &dst_cpi, 2);
    }
    reg = hal_pixart_readRegister(pixart_CONFIG_ADDR);
    reg &= ~(CONFIG_CPI);
    reg |= i;

    hal_pixart_writeRegister(pixart_WP_ADDR, 0x5a);
    hal_pixart_writeRegister(pixart_CONFIG_ADDR, reg);
    hal_pixart_writeRegister(pixart_WP_ADDR, 0x00);
    log_info("config  regs : 0x%x ", hal_pixart_readRegister(pixart_CONFIG_ADDR));
    log_info("cpi init = %d", cpi_table[i]);

}

//功能：设置CPI
static u16 hal_pixart_set_cpi(u16 dst_cpi)
{
    u8 reg = 0;
    u8 cpi_idx = -1;
    u8 i;

    for (i = 0; i < ARRAY_SIZE(cpi_table); i++) {
        if (dst_cpi == cpi_table[i]) {
            cpi_idx = i;
            syscfg_write(CFG_MOUSE_CPI_ADDR, &dst_cpi, 2);
            break;
        }
    }

    if (cpi_idx > ARRAY_SIZE(cpi_table)) {
        log_debug("cpi set fail");
        return 0;
    }

    reg = hal_pixart_readRegister(pixart_CONFIG_ADDR);
    reg &= ~(CONFIG_CPI);
    reg |= cpi_idx;
    log_info("get inddex of config  value :0x%x,cpi_idx=%d", reg, cpi_idx);
    hal_pixart_writeRegister(pixart_WP_ADDR, 0x5a);     //Unlock WP
    hal_pixart_writeRegister(pixart_CONFIG_ADDR, reg);  //set cpi
    hal_pixart_writeRegister(pixart_WP_ADDR, 0x00);	   //Lock WP

    reg = hal_pixart_readRegister(pixart_CONFIG_ADDR) & 7;
    log_debug("CONFIGURATION:CPI[2:0] = %d. idx = %d\n", reg, cpi_idx);
    log_info("config value :0x%x", hal_pixart_readRegister(pixart_CONFIG_ADDR));
    cpi_idx = (cpi_idx + 1) % ARRAY_SIZE(cpi_table);

    return cpi_table[reg & CONFIG_CPI];
}

REGISTER_OMSENSOR(optical_mouse_sensor) = {
    .OMSensor_id          = "s202",
    .OMSensor_init        = hal_pixart_init,
    .OMSensor_read_motion = hal_pixart_readMotion,
    .OMSensor_data_ready  = hal_pixart_data_ready,
    .OMSensor_status_dump = hal_pixart_status_dump,
    .OMSensor_wakeup      = hal_pixart_force_wakeup,
    .OMSensor_led_switch  = hal_pixart_led_switch,
    .OMSensor_set_cpi     = hal_pixart_set_cpi,
};

static u8 s202_idle_query(void)
{
    /* if (pdata) { */
    /* return (gpio_read(pdata->OMSensor_int_io)); */
    /* } */
    return 1;
}

REGISTER_LP_TARGET(s202_lp_target) = {
    .name = "s202",
    .is_idle = s202_idle_query,
};


static void get_overflow_status(u8 motion)
{
    u8 dxovf = 0, dyovf = 0;

    dxovf = (motion & BIT(3)) >> 3;
    dyovf = (motion & BIT(4)) >> 4;

    if (dxovf) {
        log_info(">>>>>>>>>>>>>>>>>>>DXOVF>>>>>>>>>>>>>>>>>>>>>>>>\n");
    }

    if (dyovf) {
        log_info(">>>>>>>>>>>>>>>>>>>DYOVF>>>>>>>>>>>>>>>>>>>>>>>>\n");
    }
}
#endif  /*  s202 enable */
#endif /* ifdef TCFG_OMSENSOR_ENABLE */


