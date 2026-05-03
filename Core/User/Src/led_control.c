#include "led_control.h"
#include "all.h"
#include "bluetooth_comm.h"

uint8_t aRxBuffer;			      // UART receive buffer
volatile uint8_t led_control = 0;

#define LED_PWM_ON        0U
#define LED_PWM_OFF       1000U
#define LED_FLOW_INTERVAL 200U
#define LED_BREATH_INTERVAL 5U
#define LED_BREATH_STEP   10

static volatile led_mode_t led_mode = LED_MODE_NORMAL;
static volatile uint8_t flow_index = 0;
static volatile uint16_t flow_tick = 0;
static volatile uint16_t breath_pwm = LED_PWM_ON;
static volatile int16_t breath_step = LED_BREATH_STEP;
static volatile uint16_t breath_tick = 0;
static volatile uint16_t save_tick = 0;
static volatile uint16_t pa8_pwm_value = LED_PWM_OFF;

static void LED_SetPA8(uint16_t pwm)
{
	if(pwm > LED_PWM_OFF)
	{
		pwm = LED_PWM_OFF;
	}
	pa8_pwm_value = pwm;
	__HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, pwm);
}

static void LED_SetPB(uint16_t pin, GPIO_PinState state)
{
	HAL_GPIO_WritePin(GPIOB, pin, state);
}

static void LED_SetPBOn(uint16_t pin)
{
	LED_SetPB(pin, GPIO_PIN_RESET);
}

static void LED_SetPBOff(uint16_t pin)
{
	LED_SetPB(pin, GPIO_PIN_SET);
}

static void LED_AllOff(void)
{
	LED_SetPA8(LED_PWM_OFF);
	LED_SetPBOff(GPIO_PIN_12 | GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15);
}

static void LED_AllOn(void)
{
	LED_SetPA8(LED_PWM_ON);
	LED_SetPBOn(GPIO_PIN_12 | GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15);
}

static void LED_YellowOn(void)
{
	LED_SetPA8(LED_PWM_ON);
	LED_SetPBOn(GPIO_PIN_12 | GPIO_PIN_14);
}

static void LED_YellowOff(void)
{
	LED_SetPA8(LED_PWM_OFF);
	LED_SetPBOff(GPIO_PIN_12 | GPIO_PIN_14);
}

static void LED_WhiteOn(void)
{
	LED_SetPBOn(GPIO_PIN_13 | GPIO_PIN_15);
}

static void LED_WhiteOff(void)
{
	LED_SetPBOff(GPIO_PIN_13 | GPIO_PIN_15);
}

static uint8_t LED_TakeCommand(void)
{
	uint8_t command;

	__disable_irq();
	command = led_control;
	led_control = 0;
	__enable_irq();

	return command;
}

static void LED_ShowFlowStep(uint8_t index)
{
	static const uint8_t flow_map[] = {0, 1, 2, 3, 4, 3, 2, 1};

	LED_AllOff();
	switch(flow_map[index])
	{
		case 0:
			LED_SetPA8(LED_PWM_ON);
			break;
		case 1:
			LED_SetPBOn(GPIO_PIN_15);
			break;
		case 2:
			LED_SetPBOn(GPIO_PIN_14);
			break;
		case 3:
			LED_SetPBOn(GPIO_PIN_13);
			break;
		case 4:
			LED_SetPBOn(GPIO_PIN_12);
			break;
		default:
			break;
	}
}

static void LED_EnterMode(led_mode_t mode)
{
	if(led_mode != mode)
	{
		LED_AllOff();
	}

	led_mode = mode;

	if(mode == LED_MODE_FLOW)
	{
		flow_index = 0;
		flow_tick = 0;
		LED_ShowFlowStep(flow_index);
	}
	else if(mode == LED_MODE_BREATH)
	{
		breath_pwm = LED_PWM_ON;
		breath_step = LED_BREATH_STEP;
		breath_tick = 0;
		LED_WhiteOff();
		LED_SetPBOff(GPIO_PIN_12 | GPIO_PIN_14);
		LED_SetPA8(breath_pwm);
	}
	else if(mode == LED_MODE_SAVE)
	{
		LED_WhiteOff();
		LED_SetPBOff(GPIO_PIN_12 | GPIO_PIN_14);
	}
}

static void LED_HandleCommand(uint8_t command)
{
	if(command == 0)
	{
		return;
	}

	if(command == 7)
	{
		LED_EnterMode(LED_MODE_NORMAL);
		return;
	}
	if(command == 8)
	{
		LED_EnterMode(LED_MODE_FLOW);
		return;
	}
	if(command == 9)
	{
		LED_EnterMode(LED_MODE_BREATH);
		return;
	}
	if(command == 10)
	{
		LED_EnterMode(LED_MODE_SAVE);
		return;
	}

	if(led_mode != LED_MODE_NORMAL)
	{
		return;
	}

	switch(command)
	{
		case 1:
			LED_AllOn();
			break;
		case 2:
			LED_AllOff();
			break;
		case 3:
			LED_YellowOn();
			break;
		case 4:
			LED_YellowOff();
			break;
		case 5:
			LED_WhiteOn();
			break;
		case 6:
			LED_WhiteOff();
			break;
		default:
			break;
	}
}

static void LED_FlowTask(void)
{
	if(++flow_tick < LED_FLOW_INTERVAL)
	{
		return;
	}

	flow_tick = 0;
	flow_index++;
	if(flow_index >= 8)
	{
		flow_index = 0;
	}
	LED_ShowFlowStep(flow_index);
}

static void LED_BreathTask(void)
{
	int16_t next_pwm;

	if(++breath_tick < LED_BREATH_INTERVAL)
	{
		return;
	}

	breath_tick = 0;
	next_pwm = (int16_t)breath_pwm + breath_step;

	if(next_pwm >= (int16_t)LED_PWM_OFF)
	{
		next_pwm = LED_PWM_OFF;
		breath_step = -LED_BREATH_STEP;
	}
	else if(next_pwm <= (int16_t)LED_PWM_ON)
	{
		next_pwm = LED_PWM_ON;
		breath_step = LED_BREATH_STEP;
	}

	breath_pwm = (uint16_t)next_pwm;
	LED_SetPA8(breath_pwm);
}

static void LED_SaveTask(void)
{
	uint16_t pwm = adc_buffer[1] * 10U;

	if(pwm > LED_PWM_OFF)
	{
		pwm = LED_PWM_OFF;
	}

	LED_SetPA8(pwm);
}

led_mode_t LED_Control_GetMode(void)
{
	return (led_mode_t)led_mode;
}

void LED_Control_GetStatus(led_status_t *status)
{
	if(status == NULL)
	{
		return;
	}

	status->pb15_on = (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_15) == GPIO_PIN_RESET) ? 1U : 0U;
	status->pb14_on = (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_14) == GPIO_PIN_RESET) ? 1U : 0U;
	status->pb13_on = (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_13) == GPIO_PIN_RESET) ? 1U : 0U;
	status->pb12_on = (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_12) == GPIO_PIN_RESET) ? 1U : 0U;
	status->pa8_pwm = pa8_pwm_value;
	status->mode = (led_mode_t)led_mode;
}

void LED_Control_Init(void)
{
	led_mode = LED_MODE_NORMAL;
	led_control = 0;
	LED_AllOff();
}

void LED_Control_Task(void)
{
	LED_HandleCommand(LED_TakeCommand());
}

void LED_Control_NextMode(void)
{
	switch(led_mode)
	{
		case LED_MODE_NORMAL:
			LED_EnterMode(LED_MODE_FLOW);
			break;
		case LED_MODE_FLOW:
			LED_EnterMode(LED_MODE_BREATH);
			break;
		case LED_MODE_BREATH:
			LED_EnterMode(LED_MODE_SAVE);
			break;
		case LED_MODE_SAVE:
		default:
			LED_EnterMode(LED_MODE_NORMAL);
			break;
	}
}

void LED_Control_SetNormalAll(uint8_t on)
{
	if(led_mode != LED_MODE_NORMAL)
	{
		return;
	}

	if(on)
	{
		LED_AllOn();
	}
	else
	{
		LED_AllOff();
	}
}

void LED_Control_Tick1ms(void)
{
	switch(led_mode)
	{
		case LED_MODE_FLOW:
			LED_FlowTask();
			break;
		case LED_MODE_BREATH:
			LED_BreathTask();
			break;
		case LED_MODE_SAVE:
			if(++save_tick >= 20)
			{
				save_tick = 0;
				LED_SaveTask();
			}
			break;
		case LED_MODE_NORMAL:
		default:
			break;
	}
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
	if(huart->Instance == USART1)
	{
		if(aRxBuffer >= 0x01 && aRxBuffer <= 0x0A)
		{
			led_control = aRxBuffer;
		}
		HAL_UART_Receive_IT(&huart1, &aRxBuffer, 1);
	}
	else if(huart->Instance == USART2)
	{
		Bluetooth_Comm_RxByte(bluetooth_rx_byte);
		HAL_UART_Receive_IT(&huart2, &bluetooth_rx_byte, 1);
	}
}

void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart)
{
	if(huart->Instance == USART2)
	{
		Bluetooth_Comm_TxCplt();
	}
}
