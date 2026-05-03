#ifndef __BLUETOOTH_COMM_H
#define __BLUETOOTH_COMM_H

#include "stdint.h"

extern uint8_t bluetooth_rx_byte;

void Bluetooth_Comm_Init(void);
void Bluetooth_Comm_Task(void);
void Bluetooth_Comm_RxByte(uint8_t byte);
void Bluetooth_Comm_TxCplt(void);

#endif
