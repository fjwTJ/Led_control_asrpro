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

typedef struct
{
	uint8_t pb15_on;
	uint8_t pb14_on;
	uint8_t pb13_on;
	uint8_t pb12_on;
	uint16_t pa8_pwm;
	led_mode_t mode;
} led_status_t;

extern uint8_t aRxBuffer;
extern volatile uint8_t led_control;

led_mode_t LED_Control_GetMode(void);
void LED_Control_GetStatus(led_status_t *status);
void LED_Control_Init(void);
void LED_Control_Task(void);
void LED_Control_Tick1ms(void);
void LED_Control_NextMode(void);
void LED_Control_SetNormalAll(uint8_t on);

#endif
