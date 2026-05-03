#include "adcget.h"
#include "stm32f1xx_hal_adc.h"

volatile uint16_t adc_buffer[3];

// 采集指定 ADC 通道值
uint16_t MQADC_Read(uint32_t Channel)
{
	ADC_ChannelConfTypeDef sConfig = {0};
	sConfig.Channel = Channel;                                         
	sConfig.Rank = ADC_REGULAR_RANK_1;                              
	sConfig.SamplingTime = ADC_SAMPLETIME_55CYCLES_5;                  
	if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)             
	{
		Error_Handler();
	}
	HAL_ADC_Start(&hadc1);
	HAL_ADC_PollForConversion(&hadc1, HAL_MAX_DELAY);
	return (uint16_t)HAL_ADC_GetValue(&hadc1);
}

/*
	uint16_t ADC_Value[5];
	
	ADC_Value[0] = ADC_Read(ADC_CHANNEL_1);  
	ADC_Value[1] = ADC_Read(ADC_CHANNEL_4);
	ADC_Value[2] = ADC_Read(ADC_CHANNEL_5);
	ADC_Value[3] = ADC_Read(ADC_CHANNEL_6);
	ADC_Value[4] = ADC_Read(ADC_CHANNEL_7);
*/

//((200 - MQADC_Read(ADC_CHANNEL_4) * 200/4096)-150)*3+30

// 周期读取 ADC 并更新缓存
void ADC_READ(void)
{
	if(!f_300ms) return;
	f_300ms = 0;
	adc_buffer[1] = 100 - MQADC_Read(ADC_CHANNEL_4) * 100/4096;
}
