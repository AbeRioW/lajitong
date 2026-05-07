#include "hcsr04.h"
#include "tim.h"
#include "gpio.h"

static volatile uint32_t g_pulse_start = 0;
static volatile uint32_t g_pulse_end = 0;
static volatile uint8_t g_capture_flag = 0;
static volatile uint8_t g_first_capture = 1;

void HCSR04_Start(void)
{
    g_first_capture = 1;
    g_capture_flag = 0;
    g_pulse_start = 0;
    g_pulse_end = 0;
    
    HAL_GPIO_WritePin(Trig1_GPIO_Port, Trig1_Pin, GPIO_PIN_RESET);
    for(int i = 0; i < 2; i++);
    HAL_GPIO_WritePin(Trig1_GPIO_Port, Trig1_Pin, GPIO_PIN_SET);
    for(int i = 0; i < 20; i++);
    HAL_GPIO_WritePin(Trig1_GPIO_Port, Trig1_Pin, GPIO_PIN_RESET);
    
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
