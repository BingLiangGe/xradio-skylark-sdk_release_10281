/*
 * user_key.c
 *
 *  Created on: 2022年12月16日
 *      Author: Administrator
 */
#include "user_port.h"
#include <stdio.h>

#define TOUCH_KEY1_PORT		GPIO_PORT_A
#define TOUCH_KEY1_PIN		GPIO_PIN_0
#define TOUCH_KEY2_PORT		GPIO_PORT_A
#define TOUCH_KEY2_PIN		GPIO_PIN_1

//#define KEY1_PRESS			(HAL_GPIO_ReadPin(TOUCH_KEY1_PORT,TOUCH_KEY1_PIN)==0)
//#define KEY2_PRESS			(HAL_GPIO_ReadPin(TOUCH_KEY2_PORT,TOUCH_KEY2_PIN)==0)

uint8_t KEY1_PRESS(void)
{
	if( get_hw_version()==0x201 )
	{
		if( (HAL_GPIO_ReadPin( GPIO_PORT_A,GPIO_PIN_19 )==0) )
		{
			return 1;
		}
	}else
	{
		if( HAL_GPIO_ReadPin(TOUCH_KEY1_PORT,TOUCH_KEY1_PIN)==0 )
		{
			return 1;
		}
	}
	return 0;
}
uint8_t KEY2_PRESS(void)
{
	if( get_hw_version()==0x201 )
	{
		if( HAL_GPIO_ReadPin( GPIO_PORT_A,GPIO_PIN_20 )==0 )
		{
			return 1;
		}
	}else
	{
		if( HAL_GPIO_ReadPin(TOUCH_KEY2_PORT,TOUCH_KEY2_PIN)==0 )
		{
			return 1;
		}
	}
	return 0;
}

#define SHORT_PRESS_TIME	6
#define LONG_PRESS_TIME		250
#define SHORT_PRESS_CNT_MAX 	10
#define SHORT_PRESS_OVER_MAX 	50


#define KEY1_SHORT_PRESS		(1<<0)
#define KEY2_SHORT_PRESS		(1<<1)
#define KEY1_LONG_PRESS			(1<<2)
#define KEY2_LONG_PRESS			(1<<3)
#define KEY_BOTH_LONG_PRESS		(1<<4)

uint8_t guiKeyPressOnce = 0;
uint8_t guiKeyPressOverCnt = 0;

uint8_t gucKeyPressStatus = 0;
uint16_t guiKey1PressTime = 0;
uint16_t guiKey2PressTime = 0;
void user_touch_key_init(void)
{
	if( get_hw_version()==0x201 )
	{
		GPIO_InitParam param;
		param.driving = GPIO_DRIVING_LEVEL_0;
		param.mode = GPIOx_Pn_F0_INPUT;
		param.pull = GPIO_PULL_UP;
		HAL_GPIO_Init(GPIO_PORT_A,GPIO_PIN_20, &param);
		HAL_GPIO_Init(GPIO_PORT_A,GPIO_PIN_19, &param);
	}else
	{
		GPIO_InitParam param;
		param.driving = GPIO_DRIVING_LEVEL_0;
		param.mode = GPIOx_Pn_F0_INPUT;
		param.pull = GPIO_PULL_UP;
		HAL_GPIO_Init(TOUCH_KEY1_PORT,TOUCH_KEY1_PIN, &param);
		HAL_GPIO_Init(TOUCH_KEY2_PORT,TOUCH_KEY2_PIN, &param);
	}
	/*
	param.driving = GPIO_DRIVING_LEVEL_1;
	param.mode = GPIOx_Pn_F1_OUTPUT;
	param.pull = GPIO_PULL_NONE;
	HAL_GPIO_Init(GPIO_PORT_A, GPIO_PIN_23, &param);
	HAL_GPIO_WritePin(GPIO_PORT_A, GPIO_PIN_23, GPIO_PIN_LOW);  // normal GPIO_PIN_HIGH
	*/
}


void user_key_scan(void)
{
	if(guiKeyPressOverCnt)
	{
		guiKeyPressOverCnt--;
		if(guiKeyPressOverCnt == 0)
		{
			guiKeyPressOnce=0;
		}
	}
	
	if( KEY1_PRESS() && KEY2_PRESS() )
	{
		guiKey1PressTime++;
		guiKey2PressTime++;
		if( ((guiKey1PressTime==LONG_PRESS_TIME)&&(guiKey2PressTime>=LONG_PRESS_TIME))||\
			((guiKey1PressTime>=LONG_PRESS_TIME)&&(guiKey2PressTime==LONG_PRESS_TIME))	)
		{
			gucKeyPressStatus = KEY_BOTH_LONG_PRESS ;
			printf("both key long press\n");
		}
	}else if( KEY1_PRESS() )
	{
		guiKey1PressTime++;
		guiKey2PressTime = 0;
		if(guiKey1PressTime==LONG_PRESS_TIME )
		{
			gucKeyPressStatus = KEY1_LONG_PRESS ;
			printf("key1 long press\n");
		}
	}else if( KEY2_PRESS() )
	{
		guiKey1PressTime = 0;
		guiKey2PressTime++;
		if(guiKey2PressTime==LONG_PRESS_TIME )
		{
			gucKeyPressStatus = KEY2_LONG_PRESS ;
			printf("key2 long press\n");
		}
	}else
	{
		if( guiKey1PressTime )
		{
			if( (guiKey1PressTime>=SHORT_PRESS_TIME)&&(guiKey1PressTime<LONG_PRESS_TIME) )
			{
				gucKeyPressStatus |= KEY1_SHORT_PRESS ;
				guiKeyPressOnce++;
				guiKeyPressOverCnt = SHORT_PRESS_OVER_MAX;
			}
			guiKey1PressTime = 0;
		}
		if( guiKey2PressTime )
		{
			if( (guiKey2PressTime>=SHORT_PRESS_TIME)&&(guiKey2PressTime<LONG_PRESS_TIME) )
			{
				gucKeyPressStatus |= KEY2_SHORT_PRESS ;
				guiKeyPressOnce++;
				guiKeyPressOverCnt = SHORT_PRESS_OVER_MAX;
			}
			guiKey2PressTime = 0;
		}
	}
}

/*
extern void testsavenode(void);
extern void test_ota(void);
extern int record_i2s_open(void);
uint8_t ss = 0;
extern void aiui_audio_start();
extern void testcskcmd(void);
extern void aiui_wakeup();
extern void testpwm(void);
*/
extern void user_destroy_player(void);

void user_key_process(void)
{
	user_key_scan();

	if( gucKeyPressStatus )
	{
		if( gucKeyPressStatus )
		{

			if(guiKeyPressOnce >= SHORT_PRESS_CNT_MAX)
			{
				guiKeyPressOnce = 0;
				replay_gateway_lock_status(6);
			}
			
			if( gucKeyPressStatus&KEY_BOTH_LONG_PRESS )
			{
				user_soundplayer_play( TONE_ID_34 );
				OS_MSleep(2000);
				HAL_WDG_Reboot();
			}else if( (gucKeyPressStatus&KEY1_LONG_PRESS)||(gucKeyPressStatus&KEY2_LONG_PRESS) )
			{
				if (gucKeyPressStatus&KEY1_LONG_PRESS)
				{
					//clear_node_list();
				}
				user_soundplayer_play( TONE_ID_8 );
				user_config_wifi();
			}
#if( LOCK_GATEWAY==1 )
			else if( gucLockGateway )
			{
				request_gateway_lock_status();
			}
#endif
			
#if( LOCAL_LOCK_GATEWAY==1 )
			else if( gucLocalLockGateway )
			{

			}
#endif
			else
			{
				/*if(ss==0)
				{
					listen_record_start();
				}else
				{
					aiui_audio_start();
				}*/
				//testsavenode();
				//test_ota();
				//testss();
				//testprintcart();

				//requst_server_device_list();
				//printf( "ddddddd---%d\n",get_product_type("9337719") );

				//requst_countdown_info();

				if( wifi_connect_status() )
				{
					display_state_led(3,1);
				}
				if( gucKeyPressStatus&KEY1_SHORT_PRESS )
				{
				    //send_on_off_model( 49155,1 );
					relay_toogle( RELAY1 );
					sync_control_update( 1,1,get_relay_status(1) );
				}
				if( gucKeyPressStatus&KEY2_SHORT_PRESS )
				{
				    //send_on_off_model( 49155,0 );
					relay_toogle( RELAY2 );
					sync_control_update( 1,2,get_relay_status(2) );
				}
			}
		}
		gucKeyPressStatus = 0;
	}
}

