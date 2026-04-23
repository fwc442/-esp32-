#include "stepmotor.h"

/*****************步进电机驱动移植******************
 * 文件       : 28BYJ-48步进电机HAL版本c文件
 * 版本       : V1.0-HAL
 * 日期       : 2026.03.31
 * MCU        : STM32F103C8T6
 * 接口       : PA4 PA5 PA6 PA7
 * 移植说明   : 从标准库移植到HAL库
**********************BEGIN***********************/

// 内部使用的函数，不需要在 .h 声明
static void MOTOR_Rhythm_4_1_8(uint8_t step, uint8_t dly);
static void MOTOR_Rhythm_4_1_4(uint8_t step, uint8_t dly);
static void MOTOR_Rhythm_4_2_4(uint8_t step, uint8_t dly);
static void MOTOR_Direction(uint8_t dir, uint8_t num, uint8_t dly);

void MOTOR_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    // 使能GPIO时钟
    MOTOR_GPIO_CLK_ENABLE();

    // 配置电机控制引脚
    GPIO_InitStructure.Pin = MOTOR_A_GPIO_PIN | MOTOR_B_GPIO_PIN | MOTOR_C_GPIO_PIN | MOTOR_D_GPIO_PIN;
    GPIO_InitStructure.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStructure.Pull = GPIO_NOPULL;
    GPIO_InitStructure.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(MOTOR_GPIO_PORT, &GPIO_InitStructure);

    // 初始状态：所有引脚为低电平
    MOTOR_A_LOW();
    MOTOR_B_LOW();
    MOTOR_C_LOW();
    MOTOR_D_LOW();
}

// 4相8拍驱动函数
static void MOTOR_Rhythm_4_1_8(uint8_t step, uint8_t dly)
{
    switch(step)
    {
        case 1:
            MOTOR_A_HIGH(); MOTOR_B_LOW(); MOTOR_C_LOW(); MOTOR_D_LOW();
            break;
        case 2:
            MOTOR_A_HIGH(); MOTOR_B_HIGH(); MOTOR_C_LOW(); MOTOR_D_LOW();
            break;
        case 3:
            MOTOR_A_LOW(); MOTOR_B_HIGH(); MOTOR_C_LOW(); MOTOR_D_LOW();
            break;
        case 4:
            MOTOR_A_LOW(); MOTOR_B_HIGH(); MOTOR_C_HIGH(); MOTOR_D_LOW();
            break;.
				
        case 5:
            MOTOR_A_LOW(); MOTOR_B_LOW(); MOTOR_C_HIGH(); MOTOR_D_HIGH();
            break;
        case 6:
            MOTOR_A_LOW(); MOTOR_B_LOW(); MOTOR_C_LOW(); MOTOR_D_HIGH();
            break;
        case 7:
            MOTOR_A_HIGH(); MOTOR_B_LOW(); MOTOR_C_LOW(); MOTOR_D_HIGH();
            break;
				case 8:
            MOTOR_A_HIGH(); MOTOR_B_LOW(); MOTOR_C_LOW(); MOTOR_D_LOW();
            break;
        default:
            MOTOR_A_LOW(); MOTOR_B_LOW(); MOTOR_C_LOW(); MOTOR_D_LOW();
            break;
    }
    HAL_Delay(dly);
}

// 4相4拍驱动函数
static void MOTOR_Rhythm_4_1_4(uint8_t step, uint8_t dly)
{
    switch(step)
    {
        case 1 :
            MOTOR_A_HIGH(); MOTOR_B_LOW(); MOTOR_C_LOW(); MOTOR_D_LOW();
            break;
        case 2 :
            MOTOR_A_LOW(); MOTOR_B_HIGH(); MOTOR_C_LOW(); MOTOR_D_LOW();
            break;
        case 3 :
            MOTOR_A_LOW(); MOTOR_B_LOW(); MOTOR_C_HIGH(); MOTOR_D_LOW();
            break;
        case 4 :
            MOTOR_A_LOW(); MOTOR_B_LOW(); MOTOR_C_LOW(); MOTOR_D_HIGH();
            break;
        default:
            MOTOR_A_LOW(); MOTOR_B_LOW(); MOTOR_C_LOW(); MOTOR_D_LOW();
            break;
    }
    HAL_Delay(dly);
}

// 4相2拍驱动函数
static void MOTOR_Rhythm_4_2_4(uint8_t step, uint8_t dly)
{
    switch(step)
    {
        case 1 :
            MOTOR_A_HIGH(); MOTOR_B_LOW(); MOTOR_C_LOW(); MOTOR_D_HIGH();
            break;
        case 2 :
            MOTOR_A_HIGH(); MOTOR_B_HIGH(); MOTOR_C_LOW(); MOTOR_D_LOW();
            break;
        case 3 :
            MOTOR_A_LOW(); MOTOR_B_HIGH(); MOTOR_C_HIGH(); MOTOR_D_LOW();
            break;
        case 4 :
            MOTOR_A_LOW(); MOTOR_B_LOW(); MOTOR_C_HIGH(); MOTOR_D_HIGH();
            break;
        default:
            MOTOR_A_LOW(); MOTOR_B_LOW(); MOTOR_C_LOW(); MOTOR_D_LOW();
            break;
    }
    HAL_Delay(dly);
}

static void MOTOR_Direction(uint8_t dir, uint8_t num, uint8_t dly)
{
    if(dir)
    {
        switch(num)
        {
            // 👇 修复：i<9 ！和标准库完全一样！
            case 0: for(uint8_t i=1; i<9; i++) { MOTOR_Rhythm_4_1_8(i, dly); } break;
            case 1: for(uint8_t i=1; i<5; i++) { MOTOR_Rhythm_4_1_4(i, dly); } break;
            case 2: for(uint8_t i=1; i<5; i++) { MOTOR_Rhythm_4_2_4(i, dly); } break;
            default: break;
        }
    }
    else
    {
        switch(num)
        {
            // 👇 反转保持 8→1 不动
            case 0: for(uint8_t i=8; i>0; i--) { MOTOR_Rhythm_4_1_8(i, dly); } break;
            case 1: for(uint8_t i=4; i>0; i--) { MOTOR_Rhythm_4_1_4(i, dly); } break;
            case 2: for(uint8_t i=4; i>0; i--) { MOTOR_Rhythm_4_2_4(i, dly); } break;
            default: break;
        }
    }
}

// ---------------- 这是 .h 里声明的函数，必须严格匹配 ----------------
void MOTOR_Direction_Angle(uint8_t dir, uint8_t num, uint16_t angle, uint8_t dly)
{
    for(uint16_t i=0; i < (64*angle/45); i++)
    {
        MOTOR_Direction(dir, num, dly);
    }
    MOTOR_STOP();
}

void MOTOR_STOP(void)
{
    MOTOR_A_LOW();
    MOTOR_B_LOW();
    MOTOR_C_LOW();
    MOTOR_D_LOW();
}