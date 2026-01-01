/*
 * listenai_gpio.c
 *
 *  Created on: 2023年2月1日
 *      Author: Administrator
 */

#include "listenai_gpio.h"
#include "driver/chip/hal_def.h"
#include "driver/chip/hal_gpio.h"

#define GPIO_LOG LISTEN_LOG
#define GPIO_LOGE LISTEN_LOGE
#define GPIO_LOGD LISTEN_LOGD
#define GPIO_APP_ASSERT LISTEN_APP_ASSERT

#define CASTOR_RESET_PORT     GPIO_PORT_B
#define CASTOR_RESET_PIN      GPIO_PIN_17

#define CASTOR_POWER_EN_PORT  GPIO_PORT_B
#define CASTOR_POWER_EN_PIN   GPIO_PIN_18

#define CASTOR_LOAD_PORT      GPIO_PORT_B
#define CASTOR_LOAD_PIN       GPIO_PIN_16

static const GPIO_PinMuxParam g_pinmux_ctrl[] = {
    { GPIO_PORT_A, GPIO_PIN_23,  { GPIOx_Pn_F1_OUTPUT,   GPIO_DRIVING_LEVEL_1, GPIO_PULL_NONE } }, /* PA23 CTRL */
};

static const GPIO_PinMuxParam g_pinmux_i2s_enable[] = {
	// { GPIO_PORT_A, GPIO_PIN_12, { GPIOA_P12_F4_I2S_MCLK,  GPIO_DRIVING_LEVEL_1, GPIO_PULL_NONE } },
	{ GPIO_PORT_A, GPIO_PIN_13, { GPIOA_P13_F4_I2S_BCLK,  GPIO_DRIVING_LEVEL_1, GPIO_PULL_NONE } },
	{ GPIO_PORT_A, GPIO_PIN_14, { GPIOA_P14_F4_I2S_DI,    GPIO_DRIVING_LEVEL_1, GPIO_PULL_NONE } },
	{ GPIO_PORT_A, GPIO_PIN_15, { GPIOA_P15_F4_I2S_DO,    GPIO_DRIVING_LEVEL_1, GPIO_PULL_NONE } },
	{ GPIO_PORT_A, GPIO_PIN_16, { GPIOA_P16_F4_I2S_LRCLK, GPIO_DRIVING_LEVEL_1, GPIO_PULL_NONE } },
};

static const GPIO_PinMuxParam g_pinmux_i2s_disable[] = {
	// { GPIO_PORT_A, GPIO_PIN_12, { GPIOA_P12_F4_I2S_MCLK,  GPIO_DRIVING_LEVEL_1, GPIO_PULL_NONE } },
	{ GPIO_PORT_A, GPIO_PIN_13, { GPIOx_Pn_F0_INPUT, GPIO_DRIVING_LEVEL_1, GPIO_PULL_NONE } },
	{ GPIO_PORT_A, GPIO_PIN_14, { GPIOx_Pn_F0_INPUT, GPIO_DRIVING_LEVEL_1, GPIO_PULL_NONE } },
	{ GPIO_PORT_A, GPIO_PIN_15, { GPIOx_Pn_F0_INPUT, GPIO_DRIVING_LEVEL_1, GPIO_PULL_NONE } },
	{ GPIO_PORT_A, GPIO_PIN_16, { GPIOx_Pn_F0_INPUT, GPIO_DRIVING_LEVEL_1, GPIO_PULL_NONE } },
};

static const GPIO_PinMuxParam g_pinmux_uart1_enable[] = {
		{ GPIO_PORT_A, GPIO_PIN_7, { GPIOA_P7_F2_UART1_TX,  GPIO_DRIVING_LEVEL_1, GPIO_PULL_UP } }, /* TX */
		{ GPIO_PORT_A, GPIO_PIN_6, { GPIOA_P6_F2_UART1_RX,  GPIO_DRIVING_LEVEL_1, GPIO_PULL_UP } } /* RX */
};

static const GPIO_PinMuxParam g_pinmux_uart1_disable[] = {
		{ GPIO_PORT_A, GPIO_PIN_7, { GPIOx_Pn_F0_INPUT,  GPIO_DRIVING_LEVEL_1, GPIO_PULL_UP } }, /* TX */
		{ GPIO_PORT_A, GPIO_PIN_6, { GPIOx_Pn_F0_INPUT,  GPIO_DRIVING_LEVEL_1, GPIO_PULL_UP } } /* RX */
};

//@ 872 enable castor  true-on   false-off
void castor_power_ctrl(bool ctrl)
{
	if (ctrl == true) {
		HAL_GPIO_WritePin(CASTOR_POWER_EN_PORT, CASTOR_POWER_EN_PIN, GPIO_PIN_LOW);////拉低导通
	} else {
		HAL_GPIO_WritePin(CASTOR_POWER_EN_PORT, CASTOR_POWER_EN_PIN, GPIO_PIN_HIGH);
	}
}

void i2s_enable()
{
	GPIO_LOGD("[%s][in]\n", __FUNCTION__);

	GPIO_InitParam param;
	for(int i = 0; i < sizeof(g_pinmux_i2s_enable)/sizeof(g_pinmux_i2s_enable[0]); i++){
		param.driving = g_pinmux_i2s_enable[i].config.driving;
		param.mode    = g_pinmux_i2s_enable[i].config.mode;
		param.pull    = g_pinmux_i2s_enable[i].config.pull;
		HAL_GPIO_Init(g_pinmux_i2s_enable[i].port, g_pinmux_i2s_enable[i].pin, &param);
	}
	GPIO_LOGD("[%s][out]\n", __FUNCTION__);
}

void i2s_disable()
{
	GPIO_LOGD("[%s][in]\n", __FUNCTION__);

	GPIO_InitParam param;
	for(int i = 0; i < sizeof(g_pinmux_i2s_disable)/sizeof(g_pinmux_i2s_disable[0]); i++){
		param.driving = g_pinmux_i2s_disable[i].config.driving;
		param.mode    = g_pinmux_i2s_disable[i].config.mode;
		param.pull    = g_pinmux_i2s_disable[i].config.pull;
		HAL_GPIO_Init(g_pinmux_i2s_disable[i].port, g_pinmux_i2s_disable[i].pin, &param);
		HAL_GPIO_WritePin(g_pinmux_i2s_disable[i].port, g_pinmux_i2s_disable[i].pin, GPIO_PIN_LOW);  // LOW
	}
	GPIO_LOGD("[%s][out]\n", __FUNCTION__);
}

void uart1_disable()
{
	GPIO_LOGD("[%s][in]\n", __FUNCTION__);

	GPIO_InitParam param;
	for(int i = 0; i < sizeof(g_pinmux_uart1_disable)/sizeof(g_pinmux_uart1_disable[0]); i++){
		param.driving = g_pinmux_uart1_disable[i].config.driving;
		param.mode    = g_pinmux_uart1_disable[i].config.mode;
		param.pull    = g_pinmux_uart1_disable[i].config.pull;
		HAL_GPIO_Init(g_pinmux_uart1_disable[i].port, g_pinmux_uart1_disable[i].pin, &param);
		HAL_GPIO_WritePin(g_pinmux_uart1_disable[i].port, g_pinmux_uart1_disable[i].pin, GPIO_PIN_LOW);  // LOW
	}
	GPIO_LOGD("[%s][out]\n", __FUNCTION__);
}

void uart1_enable()
{
	GPIO_LOGD("[%s][in]\n", __FUNCTION__);

	GPIO_InitParam param;
	for(int i = 0; i < sizeof(g_pinmux_uart1_enable)/sizeof(g_pinmux_uart1_enable[0]); i++){
		param.driving = g_pinmux_uart1_enable[i].config.driving;
		param.mode    = g_pinmux_uart1_enable[i].config.mode;
		param.pull    = g_pinmux_uart1_enable[i].config.pull;
		HAL_GPIO_Init(g_pinmux_uart1_enable[i].port, g_pinmux_uart1_enable[i].pin, &param);
	}
	GPIO_LOGD("[%s][out]\n", __FUNCTION__);
}

void
castor_gpio_init()
{
	GPIO_LOGD("[%s][in]\n", __FUNCTION__);
	// @ 定义XR872控制CASTOR烧录引脚
	GPIO_InitParam param;
	param.driving = GPIO_DRIVING_LEVEL_1;
	param.mode = GPIOx_Pn_F1_OUTPUT;
	param.pull = GPIO_PULL_NONE;
	HAL_GPIO_Init(CASTOR_LOAD_PORT, CASTOR_LOAD_PIN, &param);

	// @ 定义XR872控制CASTOR复位引脚
	param.driving = GPIO_DRIVING_LEVEL_1;
	param.mode = GPIOx_Pn_F1_OUTPUT;
	param.pull = GPIO_PULL_NONE;
	HAL_GPIO_Init(CASTOR_RESET_PORT, CASTOR_RESET_PIN, &param);
	HAL_GPIO_WritePin(CASTOR_RESET_PORT, CASTOR_RESET_PIN, GPIO_PIN_HIGH);  // HIGH

	//4002 power contrl
	param.driving = GPIO_DRIVING_LEVEL_1;
	param.mode = GPIOx_Pn_F1_OUTPUT;
	param.pull = GPIO_PULL_NONE;
	HAL_GPIO_Init(CASTOR_POWER_EN_PORT, CASTOR_POWER_EN_PIN, &param);

	GPIO_LOGD("[%s][out]\n", __FUNCTION__);
}

void
castor_gpio_deinit()
{
	GPIO_LOGD("[%s][in]\n", __FUNCTION__);
	HAL_GPIO_DeInit(CASTOR_LOAD_PORT, CASTOR_LOAD_PIN);
	OS_MSleep(10);
	HAL_GPIO_DeInit(CASTOR_RESET_PORT, CASTOR_RESET_PIN);
	OS_MSleep(10);
	HAL_GPIO_DeInit(CASTOR_POWER_EN_PORT, CASTOR_POWER_EN_PIN);
	GPIO_LOGD("[%s][out]\n", __FUNCTION__);
}

// @XR872控制CASTOR 复位功能
static void
castor_reset()
{
	GPIO_LOGD("[%s][in]\n", __FUNCTION__);
	i2s_disable();
	OS_MSleep(10);
	uart1_disable();
	OS_MSleep(10);

	//castor_power_ctrl(false);
	//OS_MSleep(300);//150
	castor_power_ctrl(true);
	OS_MSleep(100);

	uart1_enable();
	OS_MSleep(10);
	i2s_enable();
	GPIO_LOGD("[%s][out]\n", __FUNCTION__);
}

// @ mode : 0 XR872使能CASTOR进入烧录状态; mode : 1 XR872使能CASTOR进入复位状态
void
castor_burn(uint8_t mode)
{
	GPIO_LOGD("[%s][in]\n", __FUNCTION__);
	if (mode == 0) {
		HAL_GPIO_WritePin(GPIO_PORT_B, GPIO_PIN_16, GPIO_PIN_LOW);
	} else {
		HAL_GPIO_WritePin(GPIO_PORT_B, GPIO_PIN_16, GPIO_PIN_HIGH);
		OS_MSleep(10);
	}
	castor_reset();
	GPIO_LOGD("[%s][out]\n", __FUNCTION__);
}

// @ XR872使能功放
void
player_pa_en()
{
	GPIO_InitParam param;
	param.driving = GPIO_DRIVING_LEVEL_1;
	param.mode = GPIOx_Pn_F1_OUTPUT;
	param.pull = GPIO_PULL_NONE;
	HAL_GPIO_Init(GPIO_PORT_A, GPIO_PIN_23, &param);
	HAL_GPIO_WritePin(GPIO_PORT_A, GPIO_PIN_23, GPIO_PIN_LOW);  // normal GPIO_PIN_HIGH
}

void player_pa_diable(void)
{
	GPIO_InitParam param;
	param.driving = GPIO_DRIVING_LEVEL_1;
	param.mode = GPIOx_Pn_F1_OUTPUT;
	param.pull = GPIO_PULL_NONE;
	HAL_GPIO_Init(GPIO_PORT_A, GPIO_PIN_23, &param);
	HAL_GPIO_WritePin(GPIO_PORT_A, GPIO_PIN_23, GPIO_PIN_HIGH);  // normal GPIO_PIN_HIGH
}

void gpio_pa23_ctrl(bool flag)
{
    printf("[%s:%d][in]flag=%d\n", __func__, __LINE__, flag);
    //HAL_GPIO_WritePin(gpio_ctrl.pin_param->port, gpio_ctrl.pin_param->pin, flag ? GPIO_PIN_HIGH : GPIO_PIN_LOW);
    HAL_GPIO_WritePin(g_pinmux_ctrl[0].port, g_pinmux_ctrl[0].pin, flag ? GPIO_PIN_HIGH : GPIO_PIN_LOW);
    printf("[%s:%d][out]\n", __func__, __LINE__);
}



