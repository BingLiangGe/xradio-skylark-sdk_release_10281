/*
 * user_display.c
 *
 *  Created on: 2023年1月30日
 *      Author: Administrator
 */

#include "user_display.h"
#include "unistd.h"
#include "stdbool.h"

const uint8_t DispCode[]={0x3F,0x06,0x5B,0x4F,0x66,0x6D,0x7D,0x07,0x7F,0x6F,0x77,0x7C,0x39,0x5E,0x79,0x71,0x40,0x00};

OS_Timer_t	led_timer;
uint16_t display_time = 0;
uint16_t display_flash_on=0;

#define IN  0
#define OUT 1
#define SCL(state)  		HAL_GPIO_WritePin(GPIO_PORT_A,GPIO_PIN_4,state)
#define SDA(state)  		HAL_GPIO_WritePin(GPIO_PORT_A,GPIO_PIN_5,state)
#define SCL_MODE(mode)  HAL_GPIO_SetMode(GPIO_PORT_A,GPIO_PIN_4,mode)
#define SDA_MODE(mode)  HAL_GPIO_SetMode(GPIO_PORT_A,GPIO_PIN_5,mode)
#define GET_SDA         HAL_GPIO_ReadPin(GPIO_PORT_A,GPIO_PIN_5)

void delay_tick(uint32_t tick)
{
	//OS_MSleep(tick);
	usleep(tick*5);
}
void TM1650_START()
{

	SDA_MODE(OUT);
	SCL_MODE(OUT);
	SCL(1);
	SDA(1);
	delay_tick(1);
	SDA(0);
	delay_tick(1);
	SCL(0);
}
void TM1650_STOP()
{
	SDA(0);
	SDA_MODE(OUT);
	SCL_MODE(OUT);
	SDA(0);
	delay_tick(1);
	SCL(1);
	delay_tick(1);
	SDA(1);

}
void write_8bit( uint8_t dat)
{
 	uint8_t i;
 	SCL_MODE(OUT);
 	SDA_MODE(OUT);
	SCL(0);
	for(i=0;i<8;i++)
		{
				if(dat&0x80)
				{
					SDA(1);
				}
				else
				{
					SDA(0);
				}
					delay_tick(1);
				  SCL(1);
					delay_tick(1);
					SCL(0);
					dat<<=1;
		}
		SDA(1);
		SDA_MODE(IN);
		delay_tick(1);
		SCL(1);
		delay_tick(1);
		if(GET_SDA)
				printf("iic is nack\n");
		SCL(0);
		delay_tick(2);
}
uint8_t read_8bit()
{
	uint8_t dat,i;
	SCL_MODE(OUT);
	SDA_MODE(IN);
	dat=0;
  delay_tick(2);
	for(i=0;i<8;i++)
	{
		SCL(1);
		delay_tick(5);
		dat<<=1;
		if(GET_SDA)
		 	dat++;
		SCL(0);

	}
	SDA(1);
	delay_tick(5);
	SCL(1);
	delay_tick(3);
	if(GET_SDA)
			printf("iic is nack\n");
	SCL(0);
	SDA(0);
	delay_tick(1);
	SDA_MODE(OUT);
	return dat ;
}

void TM1650_send(uint8_t saddr,uint8_t sdate)
{
	uint8_t delay = 50 ;
	while( gucFlashOprateFlag )
	{
		OS_MSleep(100);
		delay--;
		if( delay==0 )break;
	}
	gucFlashOprateFlag = 1;
	TM1650_START();
	write_8bit(saddr);
	write_8bit(sdate);
	TM1650_STOP();
	gucFlashOprateFlag = 0;
}
uint8_t TM1650_read()
{
	uint8_t delay = 50 ;
	while( gucFlashOprateFlag )
	{
		OS_MSleep(100);
		delay--;
		if( delay==0 )break;
	}
	gucFlashOprateFlag = 1;
	uint8_t key;
	TM1650_START();
    write_8bit(0x4F);
	key=read_8bit();
	TM1650_STOP();
	gucFlashOprateFlag = 0;
	return key;
}

void TM1650_SystemCmd(uint8_t light,uint8_t segMod, uint8_t WorkMod, uint8_t Onoff)
{
	uint8_t data=(light | segMod | WorkMod | Onoff );
	TM1650_send(0x48,data);
}

void TM1650Disp(uint8_t sdate1, uint8_t sdate2, uint8_t sdate3, uint8_t sdate4)
{
	TM1650_send(0X68,sdate1);  //GID1-sdate1
	TM1650_send(0X6A,sdate2);  //GID2-sdate2
	TM1650_send(0X6C,sdate3);  //GID3-sdate3
	TM1650_send(0X6E,sdate4);  //GID4-sdate4
}
void display_no_number()
{
	if(display_time==0)
	{
		TM1650_SystemCmd(0x50,0x00,0x00,0x01);
	}
	display_time= 300;
	TM1650_send(0x68, 0x00);//0x40
	TM1650_send(0x6a, 0x00);
}

void display_number(uint8_t snum)
{
	unsigned char i,j;
    if( display_time==0 )
    {
        TM1650_SystemCmd(0x50,0x00,0x00,0x01);
    }
    display_time= 300;

    i=snum%10;
    j=snum/10;
    if(snum<10)
    {
    	TM1650_send(0x68, DispCode[j]);
    	TM1650_send(0x6a, 0x00);
    }else{
    	TM1650_send(0x68, DispCode[j]);
    	TM1650_send(0x6a, DispCode[i]);
    }
}

void turnoff_display(void)
{
	//if( display_time )
	{
		//TM1650_send(0x68, 0x00);//0x40
		//TM1650_send(0x6a, 0x00);

		TM1650_SystemCmd(0x50,0x00,0x00,0x00);
		display_time = 0;
	}
}

void led_pwr_init(void)
{
	GPIO_InitParam param;
	param.driving = GPIO_DRIVING_LEVEL_1;
	param.mode = GPIOx_Pn_F1_OUTPUT;
	param.pull = GPIO_PULL_UP;

	HAL_GPIO_Init(GPIO_PORT_B,GPIO_PIN_17, &param);
	HAL_GPIO_WritePin( GPIO_PORT_B,GPIO_PIN_17, GPIO_PIN_LOW);
	display_time=300;
}

void led_pwr_on(void)
{
	HAL_GPIO_WritePin( GPIO_PORT_B,GPIO_PIN_17, GPIO_PIN_LOW);
	display_time=300;
}


void led_pwr_off(void)
{
	HAL_GPIO_WritePin( GPIO_PORT_B,GPIO_PIN_17, GPIO_PIN_HIGH);
}

void i2c_port_init(void)
{
	GPIO_InitParam param;
	param.driving = GPIO_DRIVING_LEVEL_1;
	param.mode = GPIOx_Pn_F1_OUTPUT;
	param.pull = GPIO_PULL_UP;
	HAL_GPIO_Init(GPIO_PORT_A,GPIO_PIN_4, &param);
	HAL_GPIO_Init(GPIO_PORT_A,GPIO_PIN_5, &param);
	SDA_MODE(OUT);
	SCL_MODE(OUT);
	//HAL_GPIO_Init(GPIO_PORT_B,GPIO_PIN_17, &param);
	//HAL_GPIO_WritePin( GPIO_PORT_B,GPIO_PIN_17, GPIO_PIN_LOW);
}

void  led_timer_cb(void *arg)
{
    //printf("display_time=%d\n",display_time);
    if( display_time )
    {
        display_time--;
        if( display_time==0 )
        {
            printf("display is off\n");
            uint8_t delay = 100 ;
			
			while( gucFlashOprateFlag )
			{
				OS_MSleep(100);
				delay--;
				if( delay==0 )break;
			}
			gucFlashOprateFlag = 1;
            TM1650_SystemCmd(0x50,0x00,0x00,0x00);
			led_pwr_off();
            gucFlashOprateFlag = 0;
            return;
        }
    }else
    {
        return;
    }
    /*if(display_flash_on)
    {
    		for(int i=0;i<4;i++)
    		{
    				led_mode_t *led=&DispState_mode[i];
    				if(led->led_mode==FLASH)
    				{
    							led->led_state = led->led_state==true?false:true;
    						  display_led(led->led,led->led_state);
    				}
    		}
    }*/
}


char display_init(void)
{
	OS_Status sta;

	i2c_port_init();
	TM1650_SystemCmd(0x50,0x00,0x00,0x01);    //1������+8��ģʽ+��������ģʽ+����ʾ
	TM1650Disp(0x00,0x00,0x00,0x00);          //�ϵ��������
	display_no_number();
	sta = OS_TimerCreate(&led_timer, OS_TIMER_PERIODIC, led_timer_cb, NULL, 1000);
	if (sta != OS_OK)
	{
		printf("[%s]led timer create error %d\n",__FUNCTION__,sta);
		return -1;
	}
	OS_TimerStart(&led_timer);	
	//display_number(20);
	return 0;
}
enum  {
	 OFF=0,
	 ON,
	 FLASH,
};
typedef struct
{
  uint8_t led;
  uint8_t led_mode;
  bool led_state;
}led_mode_t;
static led_mode_t      DispState_mode[]={{0,0,false},{1,0,false},{2,0,false},{3,0,false}};
static uint8_t	DispState_led;
static void display_led(uint8_t led,bool flag)
{
	  if(display_time<=0)
	  {
		  TM1650_SystemCmd(0x50,0x00,0x00,0x01);
	  }
	  //led_pwr_on();
	  display_time= 300;
	  DispState_led=0;
	  for(int i=0;i<4;i++)
	  {
		  DispState_led|=(DispState_mode[i].led_state<<i);
	  }
	  TM1650_send(0X6C,DispState_led);  //GID3-sdate3
}


void display_state_led(uint8_t led,uint8_t led_mode)
{
	  led_mode_t *p_led=&DispState_mode[led];

	  if(led_mode!=FLASH)
	  {
			//if(p_led->led_mode==FLASH&&user_timer_led_num>0)
			{
				//user_timer_led_num--;
			}
			p_led->led_state=(led_mode==ON?true:false);

			p_led->led_mode=led_mode;
			display_led(led,p_led->led_state);
			display_flash_on=1;

			display_flash_on=0;
	  }else
	  {
			if(p_led->led_mode!=FLASH)
			{
				//user_timer_led_num++;
			}
			p_led->led_state=true;
			display_led(led,p_led->led_state);
			p_led->led_mode=led_mode;
	  }
	  p_led->led_mode=led_mode;
}




