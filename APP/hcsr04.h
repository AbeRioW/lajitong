#ifndef __HCSR04_H
#define __HCSR04_H

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"
#include <stdint.h>

void HCSR04_Start(void);
float HCSR04_GetDistance(void);
void HCSR04_IC_Callback(void);
void HCSR04_Start2(void);
float HCSR04_GetDistance2(void);
void HCSR04_IC_Callback2(void);
void HCSR04_TimeoutHandler(void);

#ifdef __cplusplus
}
#endif

#endif
