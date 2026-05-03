#include "oled_use.h"
#include "adcget.h"
#include "led_control.h"


// OLED 上电后的启动动画界面
void OLED_INITSHOW(void)
{
	OLED_Init();
	OLED_CLS();
	OLED_ON();
	OLED_ShowChar(12+0,2,'w',16);
	OLED_ShowChar(12+8,2,'a',16);
	OLED_ShowChar(12+16,2,'i',16);
	OLED_ShowChar(12+24,2,'t',16);
	OLED_ShowChar(12+40,2,'a',16);
	
	OLED_ShowChar(12+56,2,'m',16);
	OLED_ShowChar(12+64,2,'o',16);
	OLED_ShowChar(12+64+8,2,'m',16);
	OLED_ShowChar(12+64+16,2,'e',16);
	OLED_ShowChar(12+64+24,2,'n',16);
	OLED_ShowChar(12+64+32,2,'t',16);
	
	HAL_Delay(100);
	OLED_ShowChar(20,5,'o',8);
	HAL_Delay(100);
	OLED_ShowChar(20+16,5,'o',8);
	HAL_Delay(100);
	OLED_ShowChar(20+32,5,'o',8);
	HAL_Delay(100);
	OLED_ShowChar(20+48,5,'o',8);
	HAL_Delay(100);
	OLED_ShowChar(20+64,5,'o',8);
	HAL_Delay(100);
	OLED_ShowChar(20+80,5,'o',8);
}

// OLED 实时数据
static void OLED_ClearModeText(void)
{
	for(uint8_t i = 0; i < 6; i++)
	{
		OLED_ShowChar(16+16+8+i*8,6,' ',16);
	}
}

static void OLED_ShowModeText(void)
{
	static led_mode_t shown_mode = (led_mode_t)0xFF;
	led_mode_t mode = LED_Control_GetMode();

	if(shown_mode != mode)
	{
		OLED_ClearModeText();
		shown_mode = mode;
	}

	switch(mode)
	{
		case LED_MODE_FLOW:
			OLED_ShowCN(16+16+8,6,10);
			OLED_ShowCN(16+16+8+16,6,11);
			OLED_ShowCN(16+16+8+32,6,12);
			break;
		case LED_MODE_BREATH:
			OLED_ShowCN(16+16+8,6,13);
			OLED_ShowCN(16+16+8+16,6,14);
			OLED_ShowCN(16+16+8+32,6,15);
			break;
		case LED_MODE_SAVE:
			OLED_ShowCN(16+16+8,6,16);
			OLED_ShowCN(16+16+8+16,6,17);
			break;
		case LED_MODE_NORMAL:
		default:
			OLED_ShowCN(16+16+8,6,8);
			OLED_ShowCN(16+16+8+16,6,9);
			break;
	}
}

void OLED_READSHOW(void)
{
	OLED_ShowCN(32,0,0);
	OLED_ShowCN(32+16,0,1);
	OLED_ShowCN(32+16+16,0,2);
	OLED_ShowCN(32+16+16+16,0,3);
	
	OLED_ShowCN(0,3,4);
	OLED_ShowCN(16,3,5);
	OLED_ShowChar(16+16,3,':',16);
	OLED_ShowNum(16+16+8,3,adc_buffer[1],3,16);
	
	OLED_ShowCN(0,6,6);
	OLED_ShowCN(16,6,7);
	OLED_ShowChar(16+16,6,':',16);
	OLED_ShowModeText();
}
