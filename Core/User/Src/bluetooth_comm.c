#include "bluetooth_comm.h"
#include "all.h"

#define BT_PACKET_HEAD       0xA5U
#define BT_PACKET_TAIL       0x5AU
#define BT_TX_PACKET_SIZE    14U
#define BT_TX_DATA_SIZE      11U
#define BT_TX_INTERVAL_MS    50U
#define BT_CTRL_SWITCH_MODE  0x01U
#define BT_CTRL_LIGHT_ON     0x02U

typedef enum
{
	BT_RX_WAIT_HEAD = 0,
	BT_RX_WAIT_CONTROL,
	BT_RX_WAIT_CHECKSUM,
	BT_RX_WAIT_TAIL
} bt_rx_state_t;

uint8_t bluetooth_rx_byte = 0;

static uint8_t tx_packet[BT_TX_PACKET_SIZE];
static volatile uint8_t tx_busy = 0;
static uint32_t tx_last_tick = 0;
static bt_rx_state_t rx_state = BT_RX_WAIT_HEAD;
static uint8_t rx_control = 0;
static uint8_t rx_checksum = 0;

static uint8_t Bluetooth_Comm_LimitLight(uint16_t light)
{
	return (light > 100U) ? 100U : (uint8_t)light;
}

static uint16_t Bluetooth_Comm_GetPA8Brightness(uint16_t pwm)
{
	if(pwm > 1000U)
	{
		pwm = 1000U;
	}

	return 1000U - pwm;
}

static uint8_t Bluetooth_Comm_Sum(const uint8_t *data, uint8_t len)
{
	uint8_t sum = 0;

	for(uint8_t i = 0; i < len; i++)
	{
		sum = (uint8_t)(sum + data[i]);
	}

	return sum;
}

static void Bluetooth_Comm_BuildTxPacket(void)
{
	led_status_t status;
	uint16_t pa8_brightness;

	LED_Control_GetStatus(&status);
	pa8_brightness = Bluetooth_Comm_GetPA8Brightness(status.pa8_pwm);

	tx_packet[0] = BT_PACKET_HEAD;
	tx_packet[1] = Bluetooth_Comm_LimitLight(adc_buffer[1]);
	tx_packet[2] = status.pb15_on;
	tx_packet[3] = status.pb14_on;
	tx_packet[4] = status.pb13_on;
	tx_packet[5] = status.pb12_on;
	tx_packet[6] = (status.mode == LED_MODE_NORMAL) ? 1U : 0U;
	tx_packet[7] = (status.mode == LED_MODE_FLOW) ? 1U : 0U;
	tx_packet[8] = (status.mode == LED_MODE_BREATH) ? 1U : 0U;
	tx_packet[9] = (status.mode == LED_MODE_SAVE) ? 1U : 0U;
	tx_packet[10] = (uint8_t)(pa8_brightness & 0xFFU);
	tx_packet[11] = (uint8_t)((pa8_brightness >> 8) & 0xFFU);
	tx_packet[12] = Bluetooth_Comm_Sum(&tx_packet[1], BT_TX_DATA_SIZE);
	tx_packet[13] = BT_PACKET_TAIL;
}

static void Bluetooth_Comm_HandleControl(uint8_t control)
{
	if(control & BT_CTRL_SWITCH_MODE)
	{
		LED_Control_NextMode();
	}

	if(LED_Control_GetMode() == LED_MODE_NORMAL)
	{
		LED_Control_SetNormalAll((control & BT_CTRL_LIGHT_ON) ? 1U : 0U);
	}
}

void Bluetooth_Comm_Init(void)
{
	tx_busy = 0;
	tx_last_tick = HAL_GetTick();
	rx_state = BT_RX_WAIT_HEAD;
	HAL_UART_Receive_IT(&huart2, &bluetooth_rx_byte, 1);
}

void Bluetooth_Comm_Task(void)
{
	uint32_t now = HAL_GetTick();

	if(now - tx_last_tick < BT_TX_INTERVAL_MS)
	{
		return;
	}

	tx_last_tick = now;

	if(tx_busy)
	{
		return;
	}

	Bluetooth_Comm_BuildTxPacket();
	tx_busy = 1;
	if(HAL_UART_Transmit_IT(&huart2, tx_packet, BT_TX_PACKET_SIZE) != HAL_OK)
	{
		tx_busy = 0;
	}
}

void Bluetooth_Comm_RxByte(uint8_t byte)
{
	switch(rx_state)
	{
		case BT_RX_WAIT_HEAD:
			if(byte == BT_PACKET_HEAD)
			{
				rx_state = BT_RX_WAIT_CONTROL;
			}
			break;
		case BT_RX_WAIT_CONTROL:
			rx_control = byte;
			rx_state = BT_RX_WAIT_CHECKSUM;
			break;
		case BT_RX_WAIT_CHECKSUM:
			rx_checksum = byte;
			rx_state = BT_RX_WAIT_TAIL;
			break;
		case BT_RX_WAIT_TAIL:
			if(byte == BT_PACKET_TAIL && rx_checksum == rx_control)
			{
				Bluetooth_Comm_HandleControl(rx_control);
			}
			rx_state = (byte == BT_PACKET_HEAD) ? BT_RX_WAIT_CONTROL : BT_RX_WAIT_HEAD;
			break;
		default:
			rx_state = BT_RX_WAIT_HEAD;
			break;
	}
}

void Bluetooth_Comm_TxCplt(void)
{
	tx_busy = 0;
}
