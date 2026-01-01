/*
 * user_port.c
 *
 *  Created on: 2022年12月14日
 *      Author: Administrator
 */
#include "user_port.h"
#include "driver/chip/hal_gpio.h"

u8 gucGwSwCurSta = 0;
//u8 gucGwSwPreSta = 3;

#define RELAY1_PORT		GPIO_PORT_A
#define RELAY1_PIN		GPIO_PIN_2
#define RELAY2_PORT		GPIO_PORT_A
#define RELAY2_PIN		GPIO_PIN_3

void post_gateway_status(uint8_t ps );
uint8_t READ_RELAY1(void)
{
	if( get_hw_version()==0x201 )
	{
		return HAL_GPIO_ReadPin( RELAY1_PORT,GPIO_PIN_9 );
	}else
	{
		return HAL_GPIO_ReadPin( RELAY1_PORT,RELAY1_PIN );
	}
}
void RELAY1_ON(void)
{
	if( get_hw_version()==0x201 )
	{
		HAL_GPIO_WritePin( RELAY1_PORT,GPIO_PIN_9, GPIO_PIN_HIGH);gucGwSwCurSta|=1;
	}else
	{
		HAL_GPIO_WritePin( RELAY1_PORT,RELAY1_PIN, GPIO_PIN_HIGH);gucGwSwCurSta|=1;
	}
}
void RELAY1_OFF(void)
{
	if( get_hw_version()==0x201 )
	{
		HAL_GPIO_WritePin( RELAY1_PORT,GPIO_PIN_9, GPIO_PIN_LOW);gucGwSwCurSta&=0xFE;
	}else
	{
		HAL_GPIO_WritePin( RELAY1_PORT,RELAY1_PIN, GPIO_PIN_LOW);gucGwSwCurSta&=0xFE;
	}
}

uint8_t READ_RELAY2(void)
{
	if( get_hw_version()==0x201 )
	{
		return HAL_GPIO_ReadPin( RELAY1_PORT,GPIO_PIN_23 );
	}else
	{
		return HAL_GPIO_ReadPin( RELAY2_PORT,RELAY2_PIN );
	}
}
void RELAY2_ON(void)
{
	if( get_hw_version()==0x201 )
	{
		HAL_GPIO_WritePin( RELAY1_PORT,GPIO_PIN_23, GPIO_PIN_HIGH);gucGwSwCurSta|=2;
	}else
	{
		HAL_GPIO_WritePin( RELAY1_PORT,RELAY2_PIN, GPIO_PIN_HIGH);gucGwSwCurSta|=2;
	}
}
void RELAY2_OFF(void)
{
	if( get_hw_version()==0x201 )
	{
		HAL_GPIO_WritePin( RELAY1_PORT,GPIO_PIN_23, GPIO_PIN_LOW);gucGwSwCurSta&=0xFD;
	}else
	{
		HAL_GPIO_WritePin( RELAY1_PORT,RELAY2_PIN, GPIO_PIN_LOW);gucGwSwCurSta&=0xFD;
	}
}

/*
#define READ_RELAY1()		HAL_GPIO_ReadPin( RELAY1_PORT,RELAY1_PIN )
#define RELAY1_ON			HAL_GPIO_WritePin( RELAY1_PORT,RELAY1_PIN, GPIO_PIN_HIGH);gucGwSwCurSta|=1;
#define RELAY1_OFF			HAL_GPIO_WritePin( RELAY1_PORT,RELAY1_PIN, GPIO_PIN_LOW);gucGwSwCurSta&=0xFE;
#define READ_RELAY2()		HAL_GPIO_ReadPin( RELAY2_PORT,RELAY2_PIN )
#define RELAY2_ON			HAL_GPIO_WritePin( RELAY2_PORT,RELAY2_PIN, GPIO_PIN_HIGH);gucGwSwCurSta|=2;
#define RELAY2_OFF			HAL_GPIO_WritePin( RELAY2_PORT,RELAY2_PIN, GPIO_PIN_LOW);gucGwSwCurSta&=0xFD;
*/
/*
static const GPIO_PinMuxParam g_pinmux_hw1[] =
{
	{ GPIO_PORT_A, GPIO_PIN_9,  { GPIOx_Pn_F1_OUTPUT,   GPIO_DRIVING_LEVEL_1, GPIO_PULL_UP } }, //GPIO_PULL_NONE  GPIOA_P4_F4_I2C0_SCL  GPIOx_Pn_F1_OUTPUT
	{ GPIO_PORT_A, GPIO_PIN_23,  { GPIOx_Pn_F1_OUTPUT,   GPIO_DRIVING_LEVEL_1, GPIO_PULL_UP } }, //GPIO_PULL_NONE  GPIO_PULL_UP  GPIOA_P5_F4_I2C0_SDA
};
*/


void user_relay_init(void)
{

	if( get_hw_version()==0x201 )
	{
		GPIO_InitParam param;
		param.driving = GPIO_DRIVING_LEVEL_0;
		param.mode = GPIOx_Pn_F1_OUTPUT;
		param.pull = GPIO_PULL_UP;
		HAL_GPIO_Init(RELAY1_PORT,GPIO_PIN_9, &param);
		HAL_GPIO_Init(RELAY2_PORT,GPIO_PIN_23, &param);
	}else
	{
		GPIO_InitParam param;
		param.driving = GPIO_DRIVING_LEVEL_0;
		param.mode = GPIOx_Pn_F1_OUTPUT;
		param.pull = GPIO_PULL_UP;
		HAL_GPIO_Init(RELAY1_PORT,RELAY1_PIN, &param);
		HAL_GPIO_Init(RELAY2_PORT,RELAY2_PIN, &param);
	}


}
uint8_t get_relay_status(uint8_t relay)
{
	if( relay==1 )
	{
		return (gucGwSwCurSta&1);
	}else
	{
		return ((gucGwSwCurSta>>1)&1);
	}
}
void relay_toogle(relay_def_t rel )
{
	if( rel==RELAY1 )
	{
		led_pwr_on();
		if( READ_RELAY1()==RELAY_ON )
		{
			RELAY1_OFF();
		}else
		{
			RELAY1_ON() ;
		}
		post_gateway_status(1);
	}else if( rel==RELAY2 )
	{
		led_pwr_on();
		if( READ_RELAY2()==RELAY_ON )
		{
			RELAY2_OFF();
		}else
		{
			RELAY2_ON();
		}
		post_gateway_status(2);
	}
}

void relay_control(u8 powerstate, u8 status)
{
	if( powerstate==POWERSTATE_1 )
	{
		led_pwr_on();
		if( status )
		{
			RELAY1_ON() ;
		}else
		{
			RELAY1_OFF() ;
		}
		post_gateway_status(1);
	}else if( powerstate==POWERSTATE_2 )
	{
		led_pwr_on();
		if( status )
		{
			RELAY2_ON() ;
		}else
		{
			RELAY2_OFF() ;
		}
		post_gateway_status(2);
	}
}

uint8_t gucPostGwSn = 0;
void post_gateway_status(uint8_t ps )
{
	u8 info[16] = {0};
	info[0] = 1;
	info[3] = PUB_POST_MSG;

	if( ps==1 )
	{
		info[5] = 1 ;
		info[6] = POWERSTATE_1 ;
		info[8] = (gucGwSwCurSta&1) ;
	}else if( ps==2 )
	{
		info[5] = 2 ;
		info[6] = POWERSTATE_2 ;
		info[8] = ((gucGwSwCurSta>>1)&1) ;
	}
	info[14] = gucPostGwSn++;
	info[15] = 1;
	InsertData(SendToServerDatas,info);
}
void user_port_init(void)
{
	user_relay_init();
	user_touch_key_init();
	post_gateway_status( 1 );
	post_gateway_status( 2 );
}




