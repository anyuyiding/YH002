#include "cpu.h"
#if 1

#define     FIX_CORDIC_CSIN     0x0   // Fixed-point sine/cosine
#define     FIX_CORDIC_ATAN     0x1   // Fixed-point arctangent
#define     FIX_CORDIC_CABS     0x2   // Fixed-point complex magnitude
#define     FIX_CORDIC_CSINH    0x3   // Fixed-point hyperbolic sine/cosine
#define     FIX_CORDIC_ATANH    0x4   // Fixed-point hyperbolic arctangent
#define     FIX_CORDIC_DQDT     0x5   // Fixed-point hyperbolic magnitude
#define     FIX_CORDIC_EXP      0x6   // Fixed-point exponential
#define     FIX_CORDIC_LN       0x7   // Fixed-point natural logarithm
#define     FIX_CORDIC_ROOT     0x8   // Fixed-point square root
#define     FIX_CORDIC_MUL      0x9   // Fixed-point multiplication
#define     FIX_CORDIC_DIV      0xa   // Fixed-point division

#define     FLOAT_CORDIC_ADD    0xb   // Float addition
#define     FLOAT_CORDIC_SUB    0xc   // Float subtraction
#define     F2INT_CORDIC        0xd   // Float to int
#define     INT2F_CORDIC        0xe   // Int to float

#define     FLOAT_CORDIC_CSIN   0x10  // Float sine/cosine
#define     FLOAT_CORDIC_ATAN   0x11  // Float arctangent
#define     FLOAT_CORDIC_CABS   0x12  // Float complex magnitude
#define     FLOAT_CORDIC_CSINH  0x13  // Float hyperbolic sine/cosine
#define     FLOAT_CORDIC_ATANH  0x14  // Float hyperbolic arctangent
#define     FLOAT_CORDIC_DQDT   0x15  // Float hyperbolic magnitude
#define     FLOAT_CORDIC_EXP    0x16  // Float exponential
#define     FLOAT_CORDIC_LN     0x17  // Float natural logarithm
#define     FLOAT_CORDIC_ROOT   0x18  // Float square root
#define     FLOAT_CORDIC_MUL    0x19  // Float multiplication
#define     FLOAT_CORDIC_DIV    0x1a  // Float division

#define     ATAN_AN_INV         326016437  // Fixed-point inverse gain for atan
#define     ATANH_AN_INV        648270052  // Fixed-point inverse gain for atanh
#define     LN_10               233160074  // Fixed-point factor for log10
#define     ATAN_AN_INV_F       0.607252935008881f  // Float inverse gain for atan
#define     ATANH_AN_INV_F      1.207497067763071f  // Float inverse gain for atanh
#define     LN_10_F             0.434294481903251f  // Float factor for log10


AT_BLE_SLEEP_CODE
void cordic_dly(void)
{
    while (!(JL_CORDIC->CON & (1 << 7)));
}

/* __addsf3
 * Input:  float x, float y
 * Output: float result = y + x
 * Description: Perform float addition
 */
AT_BLE_SLEEP_CODE
float __addsf3(float x, float y)
{
    u32 cli = int_cli();
    unsigned long *u;
    float out;
    //cppcheck-suppress invalidPointerCast
    u = (unsigned long *)&x;
    JL_CORDIC->XDAT = *u;
    //cppcheck-suppress invalidPointerCast
    u = (unsigned long *)&y;
    JL_CORDIC->YDAT = *u;
    JL_CORDIC->CON = (FLOAT_CORDIC_ADD << 8) | 1;
    cordic_dly();
    //cppcheck-suppress invalidPointerCast
    u = (unsigned long *)&out;
    *u = JL_CORDIC->XDAT;
    int_sti(cli);
    return out;
}

/* __subsf3
 * Input:  float x, float y
 * Output: float result = y - x
 * Description: Perform float subtraction
 */
AT_BLE_SLEEP_CODE
float __subsf3(float y, float x)
{
    u32 cli = int_cli();
    unsigned long *u;
    float out;
    //cppcheck-suppress invalidPointerCast
    u = (unsigned long *)&x;
    JL_CORDIC->XDAT = *u;
    //cppcheck-suppress invalidPointerCast
    u = (unsigned long *)&y;
    JL_CORDIC->YDAT = *u;
    JL_CORDIC->CON = (FLOAT_CORDIC_SUB << 8) | 1;
    cordic_dly();
    //cppcheck-suppress invalidPointerCast
    u = (unsigned long *)&out;
    *u = JL_CORDIC->XDAT;
    int_sti(cli);
    return out;
}
/* __mulsf3
 * Input:  float x, float y
 * Output: float result = x * y
 * Description: Perform float multiplication
 */
AT_BLE_SLEEP_CODE
float __mulsf3(float x, float y)
{
    u32 cli = int_cli();
    unsigned long *u;
    float out;
    //cppcheck-suppress invalidPointerCast
    u = (unsigned long *)&x;
    JL_CORDIC->XDAT = *u;
    //cppcheck-suppress invalidPointerCast
    u = (unsigned long *)&y;
    JL_CORDIC->YDAT = *u;
    JL_CORDIC->CON = (FLOAT_CORDIC_MUL << 8) | 1;
    cordic_dly();
    //cppcheck-suppress invalidPointerCast
    u = (unsigned long *)&out;
    *u = JL_CORDIC->XDAT;
    int_sti(cli);
    return out;
}


/* __divsf3
 * Input:  float x, float y
 * Output: float result = y / x
 * Description: Perform float division
 */

AT_BLE_SLEEP_CODE
float __divsf3(float y, float x)
{
    u32 cli = int_cli();
    unsigned long *u;
    float out;
    //cppcheck-suppress invalidPointerCast
    u = (unsigned long *)&x;
    JL_CORDIC->XDAT = *u;
    //cppcheck-suppress invalidPointerCast
    u = (unsigned long *)&y;
    JL_CORDIC->YDAT = *u;
    JL_CORDIC->CON = (FLOAT_CORDIC_DIV << 8) | 1;
    cordic_dly();
    //cppcheck-suppress invalidPointerCast
    u = (unsigned long *)&out;
    *u = JL_CORDIC->XDAT;
    int_sti(cli);
    return out;
}

#if 0
/* roundf
 * Input:  float x
 * Output: long result = (long)x
 * Description: Convert float to signed long
 */

long __roundf(float x)
{
    u32 cli = int_cli();
    unsigned long *u;
    long out;
    //cppcheck-suppress invalidPointerCast
    u = (unsigned long *)&x;
    JL_CORDIC->XDAT = *u;
    JL_CORDIC->YDAT = 0;
    JL_CORDIC->CON = (F2INT_CORDIC << 8) | 1;
    cordic_dly();
    out = JL_CORDIC->XDAT;
    int_sti(cli);
    return out;
}
/* __floatsisf
 * Input:  long x
 * Output: float result = (float)x
 * Description: Convert signed long to float
 */

float __floatsisf(long x)
{
    u32 cli = int_cli();
    unsigned long *u;
    float out;
    JL_CORDIC->XDAT = x;
    JL_CORDIC->YDAT = 0;
    JL_CORDIC->CON = (INT2F_CORDIC << 8) | 1;
    cordic_dly();
    //cppcheck-suppress invalidPointerCast
    u = (unsigned long *)&out;
    *u = JL_CORDIC->XDAT;
    int_sti(cli);
    return out;
}

/* sin
 * Input:  float x (radians)
 * Output: float result = sin(x)
 * Description: Compute sine function
 */

float sin(float x)
{
    u32 cli = int_cli();
    unsigned long *u;
    float out;
    //cppcheck-suppress invalidPointerCast
    u = (unsigned long *)&x;
    JL_CORDIC->XDAT = *u;
    JL_CORDIC->YDAT = 0;
    JL_CORDIC->CON = (FLOAT_CORDIC_CSIN << 8) | 1;
    cordic_dly();
    //cppcheck-suppress invalidPointerCast
    u = (unsigned long *)&out;
    *u = JL_CORDIC->YDAT;
    int_sti(cli);
    return out;
}

/* cos
 * Input:  float x (radians)
 * Output: float result = cos(x)
 * Description: Compute cosine function
 */

float cos(float x)
{
    u32 cli = int_cli();
    unsigned long *u;
    float out;
    //cppcheck-suppress invalidPointerCast
    u = (unsigned long *)&x;
    JL_CORDIC->XDAT = *u;
    JL_CORDIC->YDAT = 0;
    JL_CORDIC->CON = (FLOAT_CORDIC_CSIN << 8) | 1;
    cordic_dly();
    //cppcheck-suppress invalidPointerCast
    u = (unsigned long *)&out;
    *u = JL_CORDIC->XDAT;
    int_sti(cli);
    return out;
}


/* exp
 * Input:  float x ([-32, 32))
 * Output: float result = exp(x)
 * Description: Compute exponential function
 */

float exp(float x)
{
    u32 cli = int_cli();
    unsigned long *u;
    float out;
    //cppcheck-suppress invalidPointerCast
    u = (unsigned long *)&x;
    JL_CORDIC->XDAT = *u;
    JL_CORDIC->YDAT = 0;
    JL_CORDIC->CON = (FLOAT_CORDIC_EXP << 8) | 1;
    cordic_dly();
    //cppcheck-suppress invalidPointerCast
    u = (unsigned long *)&out;
    *u = JL_CORDIC->XDAT;
    int_sti(cli);
    return out;
}


/* log
 * Input:  float x (>0)
 * Output: float result = ln(x)
 * Description: Compute natural logarithm
 */

float log(float x)
{
    u32 cli = int_cli();
    unsigned long *u;
    float out;
    //cppcheck-suppress invalidPointerCast
    u = (unsigned long *)&x;
    JL_CORDIC->XDAT = *u;
    JL_CORDIC->YDAT = 0;
    JL_CORDIC->CON = (FLOAT_CORDIC_LN << 8) | 1;
    cordic_dly();
    //cppcheck-suppress invalidPointerCast
    u = (unsigned long *)&out;
    *u = JL_CORDIC->XDAT;
    int_sti(cli);
    return out;
}


/* log10
 * Input:  float x (>0)
 * Output: float result = log10(x)
 * Description: Compute base-10 logarithm
 */

float log10(float x)
{
    u32 cli = int_cli();
    unsigned long *u;
    float out;
    //cppcheck-suppress invalidPointerCast
    u = (unsigned long *)&x;
    JL_CORDIC->XDAT = *u;
    JL_CORDIC->YDAT = 0;
    JL_CORDIC->CON = (FLOAT_CORDIC_LN << 8) | 1;
    cordic_dly();
    //cppcheck-suppress invalidPointerCast
    u = (unsigned long *)&out;
    *u = JL_CORDIC->XDAT;
    int_sti(cli);
    return out * LN_10_F;
}


/* sinh
 * Input:  float x ([-1, 1])
 * Output: float result = sinh(x)
 * Description: Compute hyperbolic sine
 */

float sinh(float x)
{
    u32 cli = int_cli();
    unsigned long *u;
    float out;
    //cppcheck-suppress invalidPointerCast
    u = (unsigned long *)&x;
    JL_CORDIC->XDAT = *u;
    JL_CORDIC->YDAT = 0;
    JL_CORDIC->CON = (FLOAT_CORDIC_CSINH << 8) | 1;
    cordic_dly();
    //cppcheck-suppress invalidPointerCast
    u = (unsigned long *)&out;
    *u = JL_CORDIC->YDAT;
    int_sti(cli);
    return out;
}

/* cosh
 * Input:  float x ([-1, 1])
 * Output: float result = cosh(x)
 * Description: Compute hyperbolic cosine
 */

float cosh(float x)
{
    u32 cli = int_cli();
    unsigned long *u;
    float out;
    //cppcheck-suppress invalidPointerCast
    u = (unsigned long *)&x;
    JL_CORDIC->XDAT = *u;
    JL_CORDIC->YDAT = 0;
    JL_CORDIC->CON = (FLOAT_CORDIC_CSINH << 8) | 1;
    cordic_dly();
    //cppcheck-suppress invalidPointerCast
    u = (unsigned long *)&out;
    *u = JL_CORDIC->XDAT;
    int_sti(cli);
    return out;
}

/* tanh
 * Input:  float x
 * Output: float result = tanh(x)
 * Description: Compute hyperbolic tangent
 */

float tanh(float x)
{
    u32 cli = int_cli();
    unsigned long *u;
    volatile float v;
    //cppcheck-suppress invalidPointerCast
    u = (unsigned long *)&x;
    JL_CORDIC->XDAT = *u;
    JL_CORDIC->YDAT = 0;
    JL_CORDIC->CON = (FLOAT_CORDIC_EXP << 8) | 1;
    cordic_dly();
    //cppcheck-suppress invalidPointerCast
    u = (unsigned long *)&v;
    *u = JL_CORDIC->XDAT;
    int_sti(cli);
    return 2 * v * v / (v * v + 1) - 1;
}

/* __atan2sf3
 * Input:  float x, float y
 * Output: float result = atan2(y, x)
 * Description: Compute arctangent of y/x with quadrant
 */

float __atan2sf3(float x, float y)
{
    u32 cli = int_cli();
    unsigned long *u;
    float out;
    //cppcheck-suppress invalidPointerCast
    u = (unsigned long *)&x;
    JL_CORDIC->XDAT = *u;
    //cppcheck-suppress invalidPointerCast
    u = (unsigned long *)&y;
    JL_CORDIC->YDAT = *u;
    JL_CORDIC->CON = (FLOAT_CORDIC_ATAN << 8) | 1;
    cordic_dly();
    //cppcheck-suppress invalidPointerCast
    u = (unsigned long *)&out;
    *u = JL_CORDIC->YDAT;
    int_sti(cli);
    return out;
}


/* __atanhf3
 * Input:  float x, float y
 * Output: float result = atanh(y/x)
 * Description: Compute hyperbolic arctangent of y/x
 */

float __atanhf3(float x, float y)
{
    u32 cli = int_cli();
    unsigned long *u;
    float out;
    //cppcheck-suppress invalidPointerCast
    u = (unsigned long *)&x;
    JL_CORDIC->XDAT = *u;
    //cppcheck-suppress invalidPointerCast
    u = (unsigned long *)&y;
    JL_CORDIC->YDAT = *u;
    JL_CORDIC->CON = (FLOAT_CORDIC_ATANH << 8) | 1;
    cordic_dly();
    //cppcheck-suppress invalidPointerCast
    u = (unsigned long *)&out;
    *u = JL_CORDIC->YDAT;
    int_sti(cli);
    return out;
}
#endif
#if 0
#include <complex.h>
struct data_q_struct {
    long data;
    char q;
};
/* __cabsf3
 * Input:  float x, float y
 * Output: float result = sqrt(x*x + y*y)
 * Description: Compute magnitude of complex number
 */

float __cabsf3(float x, float y)
{
    unsigned long *u;
    float out;
    //cppcheck-suppress invalidPointerCast
    u = (unsigned long *)&x;
    JL_CORDIC->XDAT = *u;
    //cppcheck-suppress invalidPointerCast
    u = (unsigned long *)&y;
    JL_CORDIC->YDAT = *u;
    JL_CORDIC->CON = (FLOAT_CORDIC_CABS << 8) | 1;
    cordic_dly();
    //cppcheck-suppress invalidPointerCast
    u = (unsigned long *)&out;
    *u = JL_CORDIC->XDAT;
    return out * ATAN_AN_INV_F;
}

/* __cabsi2
 * Input:  long x, long y
 * Output: struct data_q_struct result { data, q } representing sqrt(x*x + y*y)/2^q
 * Description: Compute fixed-point magnitude of complex number
 */

struct data_q_struct __cabsi2(long x, long y)
{
    struct data_q_struct out;
    long long tmp;
    JL_CORDIC->XDAT = x;
    JL_CORDIC->YDAT = y;
    JL_CORDIC->CON = (FIX_CORDIC_CABS << 8) | 1;
    cordic_dly();
    tmp = (long long)JL_CORDIC->XDAT * ATAN_AN_INV;
    out.data = tmp >> 0x1d;
    out.q    = JL_CORDIC->YDAT;
    return out;
}
/* __mulsi3
 * Input:  long x, long y
 * Output: struct data_q_struct result { data, q } representing x*y/2^q
 * Description: Compute fixed-point multiplication
 */

struct data_q_struct __mulsi3(long x, long y)
{
    struct data_q_struct out;
    JL_CORDIC->XDAT = x;
    JL_CORDIC->YDAT = y;
    JL_CORDIC->CON = (FIX_CORDIC_MUL << 8) | 1;
    cordic_dly();
    out.data = JL_CORDIC->XDAT;
    out.q    = JL_CORDIC->YDAT & 0xff;
    return out;
}
/* __divsi3
 * Input:  long x, long y
 * Output: struct data_q_struct result { data, q } representing y/x/2^q
 * Description: Compute fixed-point division
 */

struct data_q_struct __divsi3(long x, long y)
{
    struct data_q_struct out;
    JL_CORDIC->XDAT = x;
    JL_CORDIC->YDAT = y;
    JL_CORDIC->CON = (FIX_CORDIC_DIV << 8) | 1;
    cordic_dly();
    out.data = JL_CORDIC->XDAT;
    out.q    = JL_CORDIC->YDAT & 0xff;
    return out;
}
/* __expsi2
 * Input:  long x (fixed-point x*2^24)
 * Output: struct data_q_struct result { data, q } representing exp(x)/2^q
 * Description: Compute fixed-point exponential
 */

struct data_q_struct __expsi2(long x)
{
    struct data_q_struct out;
    JL_CORDIC->XDAT = x;
    JL_CORDIC->YDAT = 0;
    JL_CORDIC->CON = (FIX_CORDIC_EXP << 8) | 1;
    cordic_dly();
    out.data = JL_CORDIC->XDAT;
    out.q    = JL_CORDIC->YDAT & 0xff;
    return out;
}
/* __lnsi2
 * Input:  struct data_q_struct x { data, q }
 * Output: struct data_q_struct result { data, q } representing ln(x)
 * Description: Compute fixed-point natural logarithm
 */

struct data_q_struct __lnsi2(struct data_q_struct x)
{
    struct data_q_struct out;
    JL_CORDIC->XDAT = x.data;
    JL_CORDIC->YDAT = x.q & 0xff;
    JL_CORDIC->CON = (FIX_CORDIC_LN << 8) | 1;
    cordic_dly();
    out.data = JL_CORDIC->XDAT;
    out.q    = JL_CORDIC->YDAT & 0xff;
    return out;
}
/* __log10si2
 * Input:  struct data_q_struct x { data, q }
 * Output: struct data_q_struct result { data, q } representing log10(x)
 * Description: Compute fixed-point base-10 logarithm
 */

struct data_q_struct __log10si2(struct data_q_struct x)
{
    struct data_q_struct out;
    long long tmp;
    JL_CORDIC->XDAT = x.data;
    JL_CORDIC->YDAT = x.q & 0xff;
    JL_CORDIC->CON = (FIX_CORDIC_LN << 8) | 1;
    cordic_dly();
    tmp = (long long)JL_CORDIC->XDAT * LN_10;
    out.data = tmp >> 0x1d;
    out.q    = JL_CORDIC->YDAT;
    return out;
}
/* __atan2si2
 * Input:  long x, long y
 * Output: struct data_q_struct result { data, q } representing atan2(y, x)/pi*2^q
 * Description: Compute fixed-point arctangent with quadrant
 */

struct data_q_struct __atan2si2(long x, long y)
{
    struct data_q_struct out;
    JL_CORDIC->XDAT = x;
    JL_CORDIC->YDAT = y;
    JL_CORDIC->CON = (FIX_CORDIC_ATAN << 8) | 1;
    cordic_dly();
    out.data = JL_CORDIC->XDAT;
    out.q    = JL_CORDIC->YDAT & 0xff;
    return out;
}
/* __atanhsi2
 * Input:  long x, long y
 * Output: struct data_q_struct result { data, q } representing atanh(y/x)/2^q
 * Description: Compute fixed-point hyperbolic arctangent
 */

struct data_q_struct __atanhsi2(long x, long y)
{
    struct data_q_struct out;
    JL_CORDIC->XDAT = x;
    JL_CORDIC->YDAT = y;
    JL_CORDIC->CON = (FIX_CORDIC_ATANH << 8) | 1;
    cordic_dly();
    out.data = JL_CORDIC->XDAT;
    out.q    = JL_CORDIC->YDAT & 0xff;
    return out;
}
#endif
#else
#include <math.h>
float __addsf3(float x, float y);
float __subsf3(float x, float y);
float __mulsf3(float x, float y);
float __divsf3(float x, float y);
float __floatsisf(long x);

long __roundf(float x)
{
    return roundf(x);
}
#endif

static float absf(float x)
{
    return x < 0 ? -x : x;
}
// Simple test counter
#define r_printf(x, ...)  printf("\e[31m\e[1m" x "\e[0m", ## __VA_ARGS__)
static int tests_run = 0;
static int tests_failed = 0;
#define EXPECT_EQ_FLOAT(exp, act, name) do { \
    tests_run++; \
    float _exp = (exp); \
    float _act = (act); \
    if (absf(_exp - _act) > 1e-6f) { \
        r_printf("[FAIL] %s: exp=%f act=%f\n", name, _exp, _act); \
        tests_failed++; \
    } else { \
        printf("[PASS] %s: act=%f\n", name, _act); \
    } \
} while (0)

#define EXPECT_EQ_INT(exp, act, name) do { \
    tests_run++; \
    long _exp = (long)(exp); \
    long _act = (long)(act); \
    if (_exp != _act) { \
        r_printf("[FAIL] %s: exp=%ld act=%ld\n", name, _exp, _act); \
        tests_failed++; \
    } else { \
        printf("[PASS] %s: act=%ld\n", name, _act); \
    } \
} while (0)

// Tests for __addsf3
void test_addsf3(void)
{
    EXPECT_EQ_FLOAT(3.75f, __addsf3(1.5f, 2.25f), "__addsf3 1.5+2.25");
    EXPECT_EQ_FLOAT(0.0f, __addsf3(0.0f, 0.0f), "__addsf3 0+0");
    EXPECT_EQ_FLOAT(-1.0f, __addsf3(-0.5f, -0.5f), "__addsf3 -0.5+-0.5");
    EXPECT_EQ_FLOAT(2.0f, __addsf3(-1.0f, 3.0f), "__addsf3 -1+3");
    EXPECT_EQ_FLOAT(2e6f, __addsf3(1e6f, 1e6f), "__addsf3 large values");
}

// Tests for __subsf3
void test_subsf3(void)
{
    // y - x
    EXPECT_EQ_FLOAT(2.1667f, __subsf3(3.5f, 1.3333f), "__subsf3 3.5-1.3333");
    EXPECT_EQ_FLOAT(0.0f, __subsf3(1.0f, 1.0f), "__subsf3 1-1");
    EXPECT_EQ_FLOAT(-2.0f, __subsf3(-1.0f, 1.0f), "__subsf3 -1-1");
    EXPECT_EQ_FLOAT(3.0f, __subsf3(1.0f, -2.0f), "__subsf3 1-(-2)");
    EXPECT_EQ_FLOAT(0.0f, __subsf3(0.0f, 0.0f), "__subsf3 0-0");
}

// Tests for __mulsf3
void test_mulsf3(void)
{
    EXPECT_EQ_FLOAT(-11.25f, __mulsf3(-2.5f, 4.5f), "__mulsf3 -2.5*4.5");
    EXPECT_EQ_FLOAT(0.0f, __mulsf3(0.0f, 5.0f), "__mulsf3 0*5");
    EXPECT_EQ_FLOAT(-6.0f, __mulsf3(2.0f, -3.0f), "__mulsf3 2*-3");
    EXPECT_EQ_FLOAT(6.25f, __mulsf3(2.5f, 2.5f), "__mulsf3 2.5*2.5");
    EXPECT_EQ_FLOAT(1.0f, __mulsf3(1e6f, 1e-6f), "__mulsf3 scaling");
}

// Tests for __divsf3
void test_divsf3(void)
{
    EXPECT_EQ_FLOAT(-0.000134f, __divsf3(-1.0f, 7500.0f), "__divsf3 -1 / 7500");
    EXPECT_EQ_FLOAT(3.8f, __divsf3(9.5f, 2.5f), "__divsf3 9.5/2.5");
    EXPECT_EQ_FLOAT(2.5f, __divsf3(12.5f, 5.0f), "__divsf3 12.5/5");
    EXPECT_EQ_FLOAT(-2.0f, __divsf3(-6.0f, 3.0f), "__divsf3 -6/3");
    EXPECT_EQ_FLOAT(0.0f, __divsf3(0.0f, 1.0f), "__divsf3 0/1");
    EXPECT_EQ_FLOAT(1.0f, __divsf3(1e-6f, 1e-6f), "__divsf3 equal small");
}
#if 0
// Tests for __roundf
void test_roundf(void)
{
    EXPECT_EQ_INT(3, __roundf(3.1234f), "__roundf 3.1234");
    EXPECT_EQ_INT(-4, __roundf(-3.99999f), "__roundf -3.99999");
    EXPECT_EQ_INT(2, __roundf(2.5f), "__roundf 2.5");
    EXPECT_EQ_INT(4, __roundf(3.5f), "__roundf 3.5");
    EXPECT_EQ_INT(0, __roundf(0.4f), "__roundf 0.4");
    EXPECT_EQ_INT(100001, __roundf(100000.9f), "__roundf large");
    EXPECT_EQ_INT(-100000, __roundf(-100000.1f), "__roundf large neg");
}

// Tests for __floatsisf
void test_floatsisf(void)
{
    EXPECT_EQ_FLOAT(5.0f, __floatsisf(5), "__floatsisf 5");
    EXPECT_EQ_FLOAT(-5.0f, __floatsisf(-5), "__floatsisf -5");
    EXPECT_EQ_FLOAT(0.0f, __floatsisf(0), "__floatsisf 0");
    EXPECT_EQ_FLOAT(12345.0f, __floatsisf(12345), "__floatsisf large");
    EXPECT_EQ_FLOAT(-12345.0f, __floatsisf(-12345), "__floatsisf large neg");
}


void test_sin(void)
{
    EXPECT_EQ_FLOAT(0.0f, sin(0.0f), "sin(0)");
    EXPECT_EQ_FLOAT(1.0f, sin(1.57079632679f), "sin(pi/2)");
    EXPECT_EQ_FLOAT(0.0f, sin(3.14159265359f), "sin(pi)");
}
void test_cos(void)
{
    EXPECT_EQ_FLOAT(1.0f, cos(0.0f), "cos(0)");
    EXPECT_EQ_FLOAT(0.0f, cos(1.57079632679f), "cos(pi/2)");
    EXPECT_EQ_FLOAT(-1.0f, cos(3.14159265359f), "cos(pi)");
}
void test_exp(void)
{
    EXPECT_EQ_FLOAT(1.0f, exp(0.0f), "exp(0)");
    EXPECT_EQ_FLOAT(2.71828182846f, exp(1.0f), "exp(1)");
    EXPECT_EQ_FLOAT(7.38905609893f, exp(2.0f), "exp(2)");
}
void test_log(void)
{
    EXPECT_EQ_FLOAT(0.0f, log(1.0f), "log(1)");
    EXPECT_EQ_FLOAT(1.0f, log(2.71828182846f), "log(e)");
}
void test_log10(void)
{
    EXPECT_EQ_FLOAT(0.0f, log10(1.0f), "log10(1)");
    EXPECT_EQ_FLOAT(1.0f, log10(10.0f), "log10(10)");
}
void test_sinh(void)
{
    EXPECT_EQ_FLOAT(0.0f, sinh(0.0f), "sinh(0)");
    EXPECT_EQ_FLOAT(1.175201193f, sinh(1.0f), "sinh(1)");
}
void test_cosh(void)
{
    EXPECT_EQ_FLOAT(1.0f, cosh(0.0f), "cosh(0)");
    EXPECT_EQ_FLOAT(1.543080634f, cosh(1.0f), "cosh(1)");
}
void test_tanh(void)
{
    EXPECT_EQ_FLOAT(0.0f, tanh(0.0f), "tanh(0)");
    EXPECT_EQ_FLOAT(0.761594156f, tanh(1.0f), "tanh(1)");
}
void test_atan2sf3(void)
{
    /* EXPECT_EQ_FLOAT(1.57079632679f, __atan2sf3(0.0f, 1.0f), "atan2(1,0)"); */
    /* EXPECT_EQ_FLOAT(0.78539816339f, __atan2sf3(1.0f, 1.0f), "atan2(1,1)"); */
}
void test_atanhf3(void)
{
    /* EXPECT_EQ_FLOAT(0.0f, __atanhf3(1.0f, 0.0f), "atanh(0)"); */
    /* EXPECT_EQ_FLOAT(0.5493061443f, __atanhf3(1.0f, 2.0f), "atanh(2)"); */
}
#endif
#include "wdt.h"
int cordic_unit_test(void)
{
    printf("Starting CORDIC unit tests...\n");
    test_addsf3();
    test_subsf3();
    test_mulsf3();
    test_divsf3();
    /* test_roundf();    */
    /* test_floatsisf(); */
    /* test_sin();       */
    /* test_cos();       */
    /* test_exp();       */
    /* test_log();       */
    /* test_log10();     */
    /* test_sinh();      */
    /* test_cosh();      */
    /* test_tanh();      */
    /* test_atan2sf3();  */
    /* test_atanhf3();   */

    printf("Tests run: %d, Failures: %d\n", tests_run, tests_failed);
    while (1) {
        wdt_clear();
    }
    return tests_failed;
}


