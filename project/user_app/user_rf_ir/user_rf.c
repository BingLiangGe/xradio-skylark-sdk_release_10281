/*
 * user_rf.c
 *
 *  Created on: 2022年12月26日
 *      Author: Administrator
 */
#include "user_rf_ir.h"


//RF send pin
//#define RF_SEND_PORT	GPIO_PORT_A
//#define RF_SEND_PIN  	GPIO_PIN_20
//#define RF_SEND_HIGH()	HAL_GPIO_WritePin( RF_SEND_PORT,RF_SEND_PIN,GPIO_PIN_HIGH);
//#define RF_SEND_LOW()	HAL_GPIO_WritePin( RF_SEND_PORT,RF_SEND_PIN,GPIO_PIN_LOW);
/*
#define RF_RECEIVE_ENABLE_PORT	GPIO_PORT_A
#define RF_RECEIVE_ENABLE_PIN  	GPIO_PIN_8
#define RF_RECEIVE_ENABLE()		HAL_GPIO_WritePin( RF_RECEIVE_ENABLE_PORT,RF_RECEIVE_ENABLE_PIN,GPIO_PIN_LOW);
#define RF_RECEIVE_DISABLE()	HAL_GPIO_WritePin( RF_RECEIVE_ENABLE_PORT,RF_RECEIVE_ENABLE_PIN,GPIO_PIN_HIGH);

#define RF_RECEIVE_PORT			GPIO_PORT_A
#define RF_RECEIVE_PIN  		GPIO_PIN_9
#define RF_RECEIVE				HAL_GPIO_ReadPin(RF_RECEIVE_PORT,RF_RECEIVE_PIN)
*/
// RF receive ,receive enable<-->PA8; receive data out <--> PA9
void RF_SEND_HIGH(void)
{
	if( get_hw_version()==0x201 )
	{

	}else
	{
		HAL_GPIO_WritePin( GPIO_PORT_A,GPIO_PIN_20,GPIO_PIN_HIGH);
	}
}
void RF_SEND_LOW(void)
{
	if( get_hw_version()==0x201 )
	{

	}else
	{
		HAL_GPIO_WritePin( GPIO_PORT_A,GPIO_PIN_20,GPIO_PIN_LOW);
	}
}

void user_rf_init(void)
{
	//rf send
	GPIO_InitParam param;

	if( get_hw_version()==0x201 )
	{

	}else
	{
		param.driving = GPIO_DRIVING_LEVEL_0;
		param.mode = GPIOx_Pn_F1_OUTPUT;
		param.pull = GPIO_PULL_UP;
		HAL_GPIO_Init(GPIO_PORT_A,GPIO_PIN_20, &param);
		RF_SEND_LOW();
	}
	//rf receive
	param.driving = GPIO_DRIVING_LEVEL_0;
	param.mode = GPIOx_Pn_F1_OUTPUT;
	param.pull = GPIO_PULL_UP;
	HAL_GPIO_Init( RF_RECEIVE_ENABLE_PORT,RF_RECEIVE_ENABLE_PIN,&param );
	RF_RECEIVE_DISABLE();

	param.driving = GPIO_DRIVING_LEVEL_0;
	param.mode = GPIOx_Pn_F0_INPUT;
	param.pull = GPIO_PULL_UP;
	HAL_GPIO_Init( RF_RECEIVE_PORT,RF_RECEIVE_PORT,&param );

	timer_init();
	learn_gpio_control(learn_all_off);
}








