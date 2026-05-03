#ifndef __LED_CONTROL_H
#define __LED_CONTROL_H

#include "stdint.h"

typedef enum
{
	LED_MODE_NORMAL = 0,
	LED_MODE_FLOW,
	LED_MODE_BREATH,
	LED_MODE_SAVE
} led_mode_t;

extern uint8_t aRxBuffer;
extern volatile uint8_t led_control;

led_mode_t LED_Control_GetMode(void);
void LED_Control_Init(void);
void LED_Control_Task(void);
void LED_Control_Tick1ms(void);

#endif
