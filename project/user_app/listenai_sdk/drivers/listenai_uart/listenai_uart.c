/*
 * listenai_uart.c
 *
 *  Created on: 2023年2月1日
 *      Author: Administrator
 */

#include "listenai_uart.h"
#include "stdio.h"
#include "kernel/os/os_thread.h"
#include "kernel/os/os_time.h"
#include "listenai_gpio.h"

#include "./../../../../../include/net/aiui/inc/aiui_audio_control.h"

//#define WAKEUP_STRING	"xiao3"// jie2 guan3 jia1


#define WAKEUP_STRING1	"xiao3 jie2"
#define WAKEUP_STRING1_LEN	10
#define WAKEUP_STRING2	"ling3 jie2"
#define WAKEUP_STRING2_LEN	10


#define UART_LOG LISTEN_LOG
#define UART_LOGE LISTEN_LOGE
#define UART_LOGD LISTEN_LOGD
#define UART_APP_ASSERT LISTEN_APP_ASSERT

#define CSK_UARTID					UART1_ID
static UART_T *cskUartInstance;

#define CSK_UART_BUF_LEN	512
uint8_t csk_uart_buffer[CSK_UART_BUF_LEN] = {0};
uint16_t cskRecvIdx = 0;
uint32_t cskUartRecvTime = 0;

uint8_t  tip_flag=0;
uint8_t  gucGetOutlineCmd = 0;
uint32_t gOutline_dis_cnt;
extern uint32_t gClockPlaying;
extern uint8_t gucWifiConfigStatus;

__nonxip_text void  csk_uart_rx_callback(void *arg)
{
/*
	 UART_T *uart=(UART_T *)arg;
	 cskUartRecvTime = OS_TicksToMSecs(OS_GetTicks());
	 while(1)
	 {
		if (HAL_UART_IsRxReady(uart) )
		{
		     //printf("-uart--%c-\n",csk_uart_buffer[cskRecvIdx]);
			csk_uart_buffer[cskRecvIdx] = HAL_UART_GetRxData(uart);
			if( ++cskRecvIdx>=CSK_UART_BUF_LEN )
			{
				cskRecvIdx = (CSK_UART_BUF_LEN-1);
			}
		}else
		{
			  break;
		}
	 }
*/

}

// UART INIT
void csk_uart_init(void)
{
	//UART_LOGD("[%s][in]\n", __FUNCTION__);
	HAL_Status status = HAL_ERROR;
	UART_InitParam param;

	param.baudRate = BAUDRATE_115200;
	param.dataBits = UART_DATA_BITS_8;
	param.stopBits = UART_STOP_BITS_1;
	param.parity = UART_PARITY_NONE;
	param.isAutoHwFlowCtrl = 0;

	status = HAL_UART_Init(CSK_UARTID, &param);
	if( status!=HAL_OK )
	{
		return ;
	}
	HAL_UART_EnableRxDMA(CSK_UARTID);
	//cskUartInstance = HAL_UART_GetInstance(CSK_UARTID);
	//HAL_UART_EnableRxCallback(CSK_UARTID,csk_uart_rx_callback, cskUartInstance);

}

extern void aiui_wakeup();
extern void aiui_stop_play(void);

extern void print_heap(void);

extern uint32_t   heart_adjust;
extern uint8_t irSendReply;
extern uint8_t signal_finish_flag;

uint8_t keyWordLen=0;
uint16_t keyWordIdx = 0;
char keyWord[40] = {0};
void csk_uart_recv_task(void *argv)
{
	int recv_len = 0;
    static int chl_init_flag=0;
	castor_gpio_init();
	castor_burn(1);
	csk_uart_init();

	while(1)
	{
		recv_len = HAL_UART_Receive_DMA( CSK_UARTID, &csk_uart_buffer[cskRecvIdx],(CSK_UART_BUF_LEN-cskRecvIdx), 50);
		if( recv_len>0 )
		{
			cskRecvIdx += recv_len ;
			cskUartRecvTime = OS_TicksToMSecs(OS_GetTicks());
		}else
		{
			OS_MSleep(20);
		}
		if( cskRecvIdx && ( (OS_TicksToMSecs(OS_GetTicks())-cskUartRecvTime)>50 ) )
		{
		    heart_adjust = 0;
			//printf("csk_uart rx:");
            //for(int i=0;i<16;i++)
			//	printf("%x,",csk_uart_buffer[i]);
			//printf("\n");                        
			#if 1//config
			if((csk_uart_buffer[0] == 0x58)&&(csk_uart_buffer[1] == 0x46))
			{
				xr872_recive_to_4002_pro(csk_uart_buffer,cskRecvIdx);
			}
			#endif
			//if(gucWifiConfigStatus)
			//{
			//    printf("------wlan link,wait...------");
			//	continue;
			//}

			keyWordIdx = SearchSubStr( csk_uart_buffer, cskRecvIdx,"\"keyword\":\"",11 ) ;
			#if( LOCK_GATEWAY==1 )
			if( gucLockGateway )
			{
				request_gateway_lock_status();
				cskRecvIdx = 0;
				keyWordLen = 0;
				continue;
			}
			#endif
			#if( LOCAL_LOCK_GATEWAY==1 )
				if( gucLocalLockGateway )
				{
					cskRecvIdx = 0;
					keyWordLen = 0;
					continue;
				}
			#endif

			
			if(  keyWordIdx )
			{
				get_item_data( &csk_uart_buffer[keyWordIdx],keyWord,&keyWordLen );
                                gClockPlaying = 0;
				//printf("\n%s\n",keyWord);
				if( SearchSubStr(keyWord, keyWordLen, (uint8_t *)WAKEUP_STRING1, WAKEUP_STRING1_LEN )||
					SearchSubStr(keyWord, keyWordLen, (uint8_t *)WAKEUP_STRING2, WAKEUP_STRING2_LEN )	)
				{
					keyWordLen = 0;
					keyWord[0] = 0;
                    irSendReply=signal_finish_flag=0;
					print_heap();
					gucGetOutlineCmd  = 0;
					led_pwr_on();
#if 0//config
					if(!chl_init_flag)
					{
						chl_init_flag = 1;
						OS_MSleep(100);
						lj_listen_algo_i2s_ch_sel(0x1256,5);
						lj_send_proc_esr(5);
						printf("--------807->4002	 chl 1	2  8  3---------");
					}
#endif
					if( is_wifi_connect() )
					{
						display_state_led(3,1);
                        tip_flag = 0;
						aiui_all_param_init();
						paly_response_wakeup();
						#if ENABLE_AIUI
						///OS_MSleep(500);
						aiui_set_wakeup(true);
						#endif
					}else
					{
						paly_response_wakeup();
						#if ENABLE_AIUI
						if(!tip_flag)
						{
							tip_flag = 1;
							OS_MSleep(1000);
							user_soundplayer_play( TONE_ID_52 );
							wifi_reconnect_default( 200 );
						}
						#else
						user_soundplayer_play( TONE_ID_13 );
						#endif
					}
					printf("wake up.\n");
				}else
				{
					gOutline_dis_cnt  = 0;
				}
			}
			cskRecvIdx = 0;
		}
		//OS_MSleep(20);
	}
}


void offline_task(void *argv)
{
	while(1)
	{
		if( keyWordLen )
		{
			if( offline_process( keyWord, keyWordLen ) )
			{
				//aiui_audio_stop();
				gucGetOutlineCmd  = 1;
				user_soundplayer_play( TONE_ID_33 );
			}
			keyWordLen = 0;
			keyWord[0] = 0;
		}
		OS_MSleep(50);
		if((irSendReply)&&(signal_finish_flag))
		{
			irSendReply=signal_finish_flag=0;
			user_soundplayer_play( TONE_ID_33 );
		}
	}
}
static OS_Thread_t csk_uart_recv_handle;
static OS_Thread_t offline_task_handle;
void csk_uart_recv_init(void)
{
	OS_ThreadCreate( &csk_uart_recv_handle,"csk_uart_recv_task",csk_uart_recv_task,NULL,3,6144 );
	OS_ThreadCreate( &offline_task_handle,"offline_task_handle",offline_task,NULL,3,6144 );
}


