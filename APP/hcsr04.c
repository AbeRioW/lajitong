#include "hcsr04.h"
#include "tim.h"
#include "gpio.h"

static volatile uint32_t g_pulse_start = 0;
static volatile uint32_t g_pulse_end = 0;
static volatile uint8_t g_capture_flag = 0;
static volatile uint8_t g_first_capture = 1;

static volatile uint32_t g_pulse_start2 = 0;
static volatile uint32_t g_pulse_end2 = 0;
static volatile uint8_t g_capture_flag2 = 0;
static volatile uint8_t g_first_capture2 = 1;

void HCSR04_Start(void)
{
    // 先停止所有通道
    HAL_TIM_IC_Stop_IT(&htim4, TIM_CHANNEL_1);
    HAL_TIM_IC_Stop_IT(&htim4, TIM_CHANNEL_4);
    
    // 清理两个传感器的状态
    g_first_capture = 1;
    g_capture_flag = 0;
    g_pulse_start = 0;
    g_pulse_end = 0;
    
    g_first_capture2 = 1;
    g_capture_flag2 = 0;
    g_pulse_start2 = 0;
    g_pulse_end2 = 0;
    
    // 发送Trig脉冲
    HAL_GPIO_WritePin(Trig1_GPIO_Port, Trig1_Pin, GPIO_PIN_RESET);
    for(int i = 0; i < 2; i++);
    HAL_GPIO_WritePin(Trig1_GPIO_Port, Trig1_Pin, GPIO_PIN_SET);
    for(int i = 0; i < 20; i++);
    HAL_GPIO_WritePin(Trig1_GPIO_Port, Trig1_Pin, GPIO_PIN_RESET);
    
    // 启动CH1捕获
    __HAL_TIM_SET_CAPTUREPOLARITY(&htim4, TIM_CHANNEL_1, TIM_INPUTCHANNELPOLARITY_RISING);
    HAL_TIM_IC_Start_IT(&htim4, TIM_CHANNEL_1);
}

float HCSR04_GetDistance(void)
{
    float distance = 0;
    if(g_capture_flag == 1)
    {
        uint32_t pulse_width;
        if(g_pulse_end > g_pulse_start)
        {
            pulse_width = g_pulse_end - g_pulse_start;
        }
        else
        {
            pulse_width = (0xFFFF - g_pulse_start + g_pulse_end) + 1;
        }
        distance = (float)pulse_width * 0.34f / 2.0f;
        g_capture_flag = 0;
    }
    return distance;
}

void HCSR04_IC_Callback(void)
{
    if(g_first_capture)
    {
        g_pulse_start = HAL_TIM_ReadCapturedValue(&htim4, TIM_CHANNEL_1);
        __HAL_TIM_SET_CAPTUREPOLARITY(&htim4, TIM_CHANNEL_1, TIM_INPUTCHANNELPOLARITY_FALLING);
        g_first_capture = 0;
    }
    else
    {
        g_pulse_end = HAL_TIM_ReadCapturedValue(&htim4, TIM_CHANNEL_1);
        HAL_TIM_IC_Stop_IT(&htim4, TIM_CHANNEL_1);
        g_capture_flag = 1;
    }
}

void HCSR04_Start2(void)
{
    // 先停止所有通道
    HAL_TIM_IC_Stop_IT(&htim4, TIM_CHANNEL_1);
    HAL_TIM_IC_Stop_IT(&htim4, TIM_CHANNEL_4);
    
    // 清理两个传感器的状态
    g_first_capture = 1;
    g_capture_flag = 0;
    g_pulse_start = 0;
    g_pulse_end = 0;
    
    g_first_capture2 = 1;
    g_capture_flag2 = 0;
    g_pulse_start2 = 0;
    g_pulse_end2 = 0;
    
    // 发送Trig脉冲（更长的脉冲，适配CS0100A）
    HAL_GPIO_WritePin(Trig2_GPIO_Port, Trig2_Pin, GPIO_PIN_RESET);
    for(int i = 0; i < 100; i++);
    HAL_GPIO_WritePin(Trig2_GPIO_Port, Trig2_Pin, GPIO_PIN_SET);
    for(int i = 0; i < 200; i++);
    HAL_GPIO_WritePin(Trig2_GPIO_Port, Trig2_Pin, GPIO_PIN_RESET);
    
    // 配置CH4，添加滤波
    TIM_IC_InitTypeDef sConfigIC = {0};
    sConfigIC.ICPolarity = TIM_INPUTCHANNELPOLARITY_RISING;
    sConfigIC.ICSelection = TIM_ICSELECTION_DIRECTTI;
    sConfigIC.ICPrescaler = TIM_ICPSC_DIV1;
    sConfigIC.ICFilter = 4;  // 启用滤波器
    HAL_TIM_IC_ConfigChannel(&htim4, &sConfigIC, TIM_CHANNEL_4);
    
    // 启动CH4捕获
    HAL_TIM_IC_Start_IT(&htim4, TIM_CHANNEL_4);
}

float HCSR04_GetDistance2(void)
{
    float distance = 0;
    if(g_capture_flag2 == 1)
    {
        uint32_t pulse_width;
        if(g_pulse_end2 > g_pulse_start2)
        {
            pulse_width = g_pulse_end2 - g_pulse_start2;
        }
        else
        {
            pulse_width = (0xFFFF - g_pulse_start2 + g_pulse_end2) + 1;
        }
        distance = (float)pulse_width * 0.34f / 2.0f;
        g_capture_flag2 = 0;
    }
    return distance;
}

void HCSR04_IC_Callback2(void)
{
    if(g_first_capture2)
    {
        g_pulse_start2 = HAL_TIM_ReadCapturedValue(&htim4, TIM_CHANNEL_4);
        __HAL_TIM_SET_CAPTUREPOLARITY(&htim4, TIM_CHANNEL_4, TIM_INPUTCHANNELPOLARITY_FALLING);
        g_first_capture2 = 0;
    }
    else
    {
        g_pulse_end2 = HAL_TIM_ReadCapturedValue(&htim4, TIM_CHANNEL_4);
        HAL_TIM_IC_Stop_IT(&htim4, TIM_CHANNEL_4);
        g_capture_flag2 = 1;
    }
}

void HCSR04_TimeoutHandler(void)
{
    HAL_TIM_IC_Stop_IT(&htim4, TIM_CHANNEL_1);
    HAL_TIM_IC_Stop_IT(&htim4, TIM_CHANNEL_4);
}
