#ifndef __ADCGET_H
#define __ADCGET_H

#include "all.h"

uint16_t MQADC_Read(uint32_t Channel);
void ADC_READ(void);

extern volatile uint16_t adc_buffer[3];

#endif
