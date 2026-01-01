/*
 * Copyright (C) 2017 XRADIO TECHNOLOGY CO., LTD. All rights reserved.
 *
 *  Redistribution and use in source and binary forms, with or without
 *  modification, are permitted provided that the following conditions
 *  are met:
 *    1. Redistributions of source code must retain the above copyright
 *       notice, this list of conditions and the following disclaimer.
 *    2. Redistributions in binary form must reproduce the above copyright
 *       notice, this list of conditions and the following disclaimer in the
 *       documentation and/or other materials provided with the
 *       distribution.
 *    3. Neither the name of XRADIO TECHNOLOGY CO., LTD. nor the names of
 *       its contributors may be used to endorse or promote products derived
 *       from this software without specific prior written permission.
 *
 *  THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 *  "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 *  LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
 *  A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
 *  OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 *  SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 *  LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 *  DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 *  THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 *  (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 *  OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */
#include "common/framework/platform_init.h"
#include <stdio.h>
#include "kernel/os/os.h"
#include "listenai_uart.h"
#include "includes.h"

#include "driver/chip/system_chip.h"

//#define  __use_new_board__

uint32_t   heart_adjust=0;

uint16_t guiHwVersion = 0;

uint8_t gucLockGateway = 0;
uint8_t gucLocalLockGateway=0;

uint16_t guiUserTimeTick = 0;
uint16_t aiuiFailureTick = 0;
static uint32_t   heart_cnt;
static uint32_t   clock_cnt;
static uint16_t   ota_delay;
static uint16_t   ota_server_flag;


extern uint32_t   gOutline_dis_cnt;
extern uint8_t    gucGetOutlineCmd;
extern uint32_t   gClockPlaying;

static uint16_t   flash_wifi_led;

uint16_t get_hw_version(void)
{
#ifdef __use_new_board__
	return 0x201 ;
#else
	return guiHwVersion ;
#endif
}

uint16_t get_user_timetick(void)
{
	return guiUserTimeTick ;
}

uint16_t get_timetick_span(uint16_t startTime)
{
	if(guiUserTimeTick>=startTime)
	{
		return (guiUserTimeTick-startTime);
	}else
	{
		return ((0xFFFF-startTime)+guiUserTimeTick);
	}
}

char *gateway_get_device_id(void)
{
	return gateway_mac_address();
}

//0:dis
//1:connected
uint8_t is_wifi_connect(void)
{
	//if( get_mqtt_connect_status() )
	if( wifi_connect_status()&&get_mqtt_connect_status() )
	//if( wifi_connect_status() )
	{
		return 1;
	}else
	{
		printf("mqtt_connect_status=%d,wifi_connect_status=%d\n",get_mqtt_connect_status(),wifi_connect_status());
		return 0;
	}
}

void print_heap(void)
{
	#if DEBUG_ENABLE
	uint8_t *start, *end, *current;
	heap_get_space(&start, &end, &current);
	printf("heap total %u, use %u, free %u\n",end - start, current - start, end - current );
	#endif
}

#include <time.h>
#include <sys/time.h>

void user_tisp_cur_date(void)
{
	static uint8_t flag=0;
	
	time_t timep;																 
	struct tm *p;																 
	time(&timep);																 
	p = gmtime(&timep); 														 
	struct timeval tv_now;														 
	gettimeofday(&tv_now, NULL);		
	//printf("\nyear:%d,mon:%d,day:%d,hour:%d,min:%d,sec:%d\n",(p->tm_year + 1900),(p->tm_mon + 1),p->tm_mday,(p->tm_hour + 8),p->tm_min,p->tm_sec);
	if(flag)
	{
	    flag = 0;
        HAL_WDG_Reboot();
	}

	if((p->tm_hour + 8)>24)
	{
		if((((p->tm_hour + 8)-24)== 3)&&(p->tm_min == 0))
		{
		    flag = 1;
			printf("\n---------About to restart...... -------------\n");
		}
	}

}

//#define  _WANBING_TEST_

void polling_1S(void)
{
#ifdef _WANBING_TEST_
    static int time_cnt=0;
    static int test_flag=0;
	time_cnt++;
	if(time_cnt >= 12)//36)
	{
	    time_cnt = 0;
		if(test_flag == 0)
		{
			open_all();
			test_flag = 1;
		}
		else
		{
			closed_all();
			test_flag = 0;
		}
	}
#endif
#if 0
	uint8_t *start, *end, *current;
	
	heap_get_space(&start, &end, &current);

	#if DEBUG_ENABLE
	printf("heap total %u, use %u, free %u\n",end - start, current - start, end - current );
	#endif
	if((end - current)<10000)
	{
		//printf("mem lose ...reboot\n");
		//HAL_WDG_Reboot();
	}
#else
    user_tisp_cur_date();

#endif
}
uint32_t gulLoopTime = 0;
char check_main_loop(void)
{
	if( (OS_GetTime()-gulLoopTime)>18 )
	{
		return 1;
	}
	return 0;
}
extern size_t xPortGetFreeHeapSize( void );
int main(void)
{
	OS_MSleep(1000);
	platform_init();	
	SysStartupStateInit();	
	user_port_init();
	OS_MSleep(100);
	guiHwVersion = read_hw_version();
	user_kv_init();
	wifimgr_init();
	user_mqtt_init();
	mesh_thread_init();	
	
	user_rf_init();
	display_init();	
	csk_uart_recv_init();
	user_i2s_pcm_init();
	device_list_init();
	aiuiAudInstance();//Jeff,aiui
    
#if( LOCK_GATEWAY==1 )
	{
		uint8_t gwlock[4] = {0};
		uint8_t rlen = 0;
		if( read_key( "GWLK",gwlock,&rlen ) )
		{
			gucLockGateway = gwlock[0];
			if( gucLockGateway )
			{
				relay_control( POWERSTATE_1,0 );
				relay_control( POWERSTATE_2,0 );
			}
		}

	}
#endif

#if( LOCAL_LOCK_GATEWAY==1 )
		{
			uint8_t gwlock1[4] = {0};
			uint8_t rlen1 = 0;
			if( read_key( "LGW",gwlock1,&rlen1 ) )
			{
				gucLocalLockGateway = gwlock1[0];

				if( gucLocalLockGateway )
				{
					relay_control( POWERSTATE_1,0 );
					relay_control( POWERSTATE_2,0 );
				}
			}

				printf("\n---read----%d-------\n",gucLocalLockGateway);
		
		}

#endif


	printf("20230821&21:00,%s,%s,%s,%s\n",GATEWAY_SW_VERSION,GATEWAY_HW_VERSION,gateway_mac_address(),gateway_secret());
	if( is_power_on() )
	{
		if(is_readgateway_info_ok() == 1)
		{
		if( GATEWAY_TYPE!=2 )
		{
			user_soundplayer_play( TONE_ID_5 );//TONE_ID_41
		}else
		{
			user_soundplayer_play( TONE_ID_22 );
		}
		}else
			user_soundplayer_play( TONE_ID_73 );
		gucPlayVioceWifiConnect = 1;
		//evs_time_start_sync();
	}
	ota_delay = get_user_timetick();
    ota_server_flag = 0;
	led_pwr_init();
	while (1)
	{
		wifi_config_process();
		user_key_process();
		signal_data_process();
		guiUserTimeTick++;

		if( (guiUserTimeTick%50)==0 )
		{
			gulLoopTime = OS_GetTime();
			if(wifi_config_status())
			{
				if(flash_wifi_led == 0)
				{
					flash_wifi_led = 1;
					display_state_led(3,1);
				}
				else
				{
					flash_wifi_led=0;
					display_state_led(3,0);
				}
			}

		}
		if(aiui_get_wakeup())
		{
			aiuiFailureTick++;
			if(aiuiFailureTick > 30)
			{
			    printf("\nreboot......thread kill\n");
				OS_MSleep(100);
				HAL_WDG_Reboot();
			}
		}else aiuiFailureTick=0;
#if 1
        heart_cnt++;
		if(heart_cnt >= 1000)
		{
			//if(heart_adjust >= 3)
			//if(heart_adjust >= 2)
			//{
			//    printf("\nreboot...uart kill\n");
			//	OS_MSleep(100); 
			//	HAL_WDG_Reboot();
			//}

			lj_send_proc_esr(7);
			heart_adjust++;
			heart_cnt=0;
			//printf("\n-------4002 heart-------\n");
		}
#endif
       if(gClockPlaying)
       	{
       		clock_cnt++;
			if(clock_cnt >= 3000)
				gClockPlaying=0;
			
       	}else
			clock_cnt=0;

#if (GATEWAY_TYPE!=2 )	
        execute_insert_scene();
		scene_execute_exit();
#endif
        srv_player_stop_replay();
		if(gucGetOutlineCmd)
		{
			gOutline_dis_cnt++;
			//if(gOutline_dis_cnt >= 560)
			if(gOutline_dis_cnt >= 600)
			{
				gOutline_dis_cnt = 0;
				gucGetOutlineCmd = 0;
				#if (( GATEWAY_TYPE ==1 )||( GATEWAY_TYPE ==2 ))
				user_soundplayer_play( TONE_ID_44 );
				#endif
			}
		}
		else
			gOutline_dis_cnt = 0;


		if(( get_timetick_span(ota_delay) > 1500 )&&(!ota_server_flag))
		{			
		    ota_server_flag=1;
			publish_device_version(0,0,0, 0);
		}

#if 0 
		if((guiUserTimeTick%250) == 0)
		{
			//polling_1S();			
		}
#endif
		OS_MSleep(20);
	}
	return 0;
}













