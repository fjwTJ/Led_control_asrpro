#include "interrupt.h"

static uint16_t cnt_300ms = 0;
volatile uint8_t f_300ms = 0;
static uint16_t cnt_400ms = 0;


void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  if(htim->Instance == TIM2)
  {
	LED_Control_Tick1ms();
	if(++cnt_400ms == 400)
	{
		cnt_400ms = 0;
	}
	if(++cnt_300ms == 300)
	{
		cnt_300ms = 0;
		f_300ms = 1;
	}
  }
}
