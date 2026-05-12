#include "uln2003.h"

uint8_t step_index = 0;

const uint8_t step_sequence[8] = {
    0x01, 0x03, 0x02, 0x06, 0x04, 0x0C, 0x08, 0x09
};

void ULN2003_SetStep(uint8_t step)
{
    HAL_GPIO_WritePin(ULN2003_IN1_GPIO_Port, ULN2003_IN1_Pin, (step & 0x01) ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(ULN2003_IN2_GPIO_Port, ULN2003_IN2_Pin, (step & 0x02) ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(ULN2003_IN3_GPIO_Port, ULN2003_IN3_Pin, (step & 0x04) ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(ULN2003_IN4_GPIO_Port, ULN2003_IN4_Pin, (step & 0x08) ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void ULN2003_Init(void)
{
    ULN2003_SetStep(0x00);
}

void ULN2003_Rotate(int16_t angle)
{
    int32_t steps = (int32_t)angle * 4096 / 360;
    int32_t i;
    
    if (steps > 0) {
        for (i = 0; i < steps; i++) {
            step_index = (step_index + 1) % 8;
            ULN2003_SetStep(step_sequence[step_index]);
            HAL_Delay(2);
        }
    } else if (steps < 0) {
        steps = -steps;
        for (i = 0; i < steps; i++) {
            step_index = (step_index - 1 + 8) % 8;
            ULN2003_SetStep(step_sequence[step_index]);
            HAL_Delay(2);
        }
    }
    
    ULN2003_SetStep(0x00);
}
