/*
 * user_i2s.c
 *
 *  Created on: 2023年2月21日
 *      Author: Administrator
 */


#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "kernel/os/os.h"
#include "driver/chip/hal_snd_card.h"
#include "audio/pcm/audio_pcm.h"
#include "audio/manager/audio_manager.h"
#include "common/framework/platform_init.h"
#if (__CONFIG_OS_FREERTOS_VER == 80203)
#include "kernel/FreeRTOS/FreeRTOSv8.2.3/FreeRTOS.h"
#include "kernel/FreeRTOS/FreeRTOSv8.2.3/event_groups.h"
#include "kernel/FreeRTOS/FreeRTOSv8.2.3/queue.h"
#elif (__CONFIG_OS_FREERTOS_VER == 100201)
#include "kernel/FreeRTOS/FreeRTOSv10.2.1/FreeRTOS.h"
#include "kernel/FreeRTOS/FreeRTOSv10.2.1/event_groups.h"
#include "kernel/FreeRTOS/FreeRTOSv10.2.1/queue.h"
#include "kernel/FreeRTOS/FreeRTOSv10.2.1/task.h"
#endif
#include "./drivers/listenai_uart/uart_protocol.h"



#include "listenai_upload_record.h"
//#define NO_USE_PLAY
extern void Set_LastGuardStatus(int param);
extern void aiui_setcontinue_playtag(int flag);

#define ENABLE_RECORD	0
//#define NOT_CONFIG_4002//not use

#define I2S_SAMP_CNT (160)
#define I2S_SAMP_RATE (16000)
#define I2S_CHN_CNT (4)
#define I2S_BIT_WIDTH (PCM_FORMAT_S32_LE)
#define I2S_QUE_CNT (20)
#define I2S_DRV_BUF_CNT (4)
#define I2S_SND_CARD (3)//SND_CARD_3
#define RX_OVERRUN_THRESHOLD (0x100)
#define CHANNELS_NUMS (4)
#define DELAY_1MS (1)
#define DELAY_5MS (5)
#define DELAY_COUNT (3)

//typedef unsigned char bool;
#define true  1
#define false 0


#ifdef NO_USE_PLAY
int init_start=1;
#endif

#if 1
typedef enum {
	e_listen_error_success = 0,  // 操作成功，或者无错误
	e_listen_error_failed = -1,  // 一般原因导致的失败
	e_listen_error_busy = -2,  // 设备忙导致的失败
	e_listen_error_invalid = -3,  // 无效调度导致的失败
	e_listen_error_unknown = -4,  // 未知语音导致的失败
} listen_error_e;
#endif
/*
typedef enum {
	e_listen_record_channel_mute = 0,  // 映射到该声道的通道，将输出纯零静音数据
	e_listen_record_channel_mic1 = 1,  // 映射到该声道的通道，将输出麦克风1中的语音数据
	e_listen_record_channel_mic2 = 2,  // 映射到该声道的通道，将输出麦克风2中的语音数据
	e_listen_record_channel_ref1 = 3,  // 映射到该声道的通道，将输出回采参考语音数据中的第1声道数据
	e_listen_record_channel_ref2 = 4,  // 映射到该声道的通道，将输出回采参考语音数据中的第2声道数据
	e_listen_record_channel_cae1 = 5,  // 映射到该声道的通道，将输出降噪后语音数据中的第1声道数据
	e_listen_record_channel_cae2 = 6,  // 映射到该声道的通道，将输出降噪后语音数据中的第2声道数据
	e_listen_record_channel_test = 7,  // 测试数据
	e_listen_record_channel_cae3 = 8,  // 映射到该声道的通道，将输出降噪后语音数据中的第3声道数据
} listen_record_channel_mask_e;

typedef struct {
	short *ch1;
	short *ch2;
	short *ch3;
	short *ch4;
	int samples;
} listen_record_data_t;
*/

// @描  述:	录音回调函数
// @参  数：[O]data[0-3]	录音通道1-4数据
// 			[O]samples		采样点个数（每个采样点固定16比特位宽，即2个字节）
// @返回值：无
// @说
// 明：最多支持4个通道同时输出，每个通道可以任意映射7个不同的声道（MIC1、MIC2、REF1、REF2、CAE1、CAE2、CAE3）
typedef void (*listen_record_callback_t)(listen_record_data_t *audio);

// @描  述:	录音配置结构体
// @说
// 明：最多支持4个通道同时输出，每个通道可以任意映射7个不同的语音声道（MIC1、MIC2、REF1、REF2、CAE1、CAE2、CAE3）和静音通道（MUTE）
typedef struct {
	listen_record_callback_t record_cb;  // 录音数据回调函数指针

	unsigned short
			channels_mask;  // 录音通道映射器，对应值为listen_record_channel_mask_e枚举的组合，其中：
							// 比特15-12：表示通道1；	比特11- 8：表示通道2；
							// 比特7 - 4：表示通道3；	比特3 - 0：表示通道4；
							// 比如0x1205表示，通道1映射到MIC1，通道2映射到MIC2，通道3纯零输出、通道4映射到CAE1
} listen_record_config_t;

#define rec_i2s_buf_max_len     20//36//100//

typedef uint32_t lj_aud_i2s_dat[I2S_SAMP_CNT][I2S_CHN_CNT];
typedef uint16_t aud_app_dat[I2S_CHN_CNT][I2S_SAMP_CNT];
typedef struct {	
	uint32_t cnt;
	uint32_t pos;
	aud_app_dat aud_app_buf;
    lj_aud_i2s_dat rbuf[rec_i2s_buf_max_len];	
} i2s_fifo_t;


i2s_fifo_t *i2sCache = NULL;

static int aiui_i2s_cache_init(void)
{
	//i2sCache = (i2s_fifo_t *)psram_malloc(sizeof(i2s_fifo_t));
	i2sCache = (i2s_fifo_t *)malloc(sizeof(i2s_fifo_t));
	//printf("-----aiui_i2s_cache_init--------%d---\n",(sizeof(i2s_fifo_t)));
    if(i2sCache == NULL)
		printf("aiui_i2s_cache_init fail...\n");
    i2sCache->cnt = 0;
	i2sCache->pos = 0;

}

int aiui_all_param_init(void)
{
    i2sCache->cnt = 0;
	i2sCache->pos = 0;
	memset(i2sCache->aud_app_buf,0,sizeof(aud_app_dat));
	memset(i2sCache->rbuf,0,sizeof(lj_aud_i2s_dat)*rec_i2s_buf_max_len);
	aiui_param_init();
}

int s_aiui_ready=0;

#define SAMPLE_SIZE         2
#define SAMPLE_10MS         160//320;//160   /* for 16 kHz */
#define SAMPLE_RATE         16000
#define AUDIO_CARD_ID       3


//I2S Test configlj_aud_i2s_dat *addr = &i2sCache->rbuf[i2sCache->pos++ % rec_i2s_buf_max_len];
#define I2S_TEST_SND_CARD		SND_CARD_3
#define I2S_TEST_LOOP_BACK_EN	1

#define I2S_TEST_SAMPLE_RATE	16000	//[8000,16000,32000, 12000,24000,48000, 11025,22050,44100]
#define I2S_TEST_CHANNEL_NUMS	2		//[1,2]
#define I2S_TEST_RESOLUTION		32		//[8,12,16,20,24,28,32]


unsigned int tx_data_32bit[32] = {
	0x12345678, 0x12345678, 0x12345678, 0x12345678, 0x12345678, 0x12345678, 0x12345678, 0x12345678,
	0x12345678, 0x12345678, 0x12345678, 0x12345678, 0x12345678, 0x12345678, 0x12345678, 0x12345678,
	0x12345678, 0x12345678, 0x12345678, 0x12345678, 0x12345678, 0x12345678, 0x12345678, 0x12345678,
	0x12345678, 0x12345678, 0x12345678, 0x12345678, 0x12345678, 0x12345678, 0x12345678, 0x12345678,
};


#if 1

typedef enum {
	e_algo_none = 0,
	e_algo_init = 1,
	e_algo_start = 2,
	e_algo_stop = 3,
	e_algo_deinit = 4,
	e_algo_i2s_ch_sel = 5,
	e_algo_i2s_test = 6,
	e_algo_heartbeat = 7,
	e_algo_version_query = 8,
	e_algo_all_version_query = 9,
	e_algo_cst_kw = 10,
	e_algo_adc_set =11,
} algo_config_type_e;

typedef struct {

	int mode;  // algo mode
	int timeout;  // mult-shot total timeout
	uint8_t i2s_ch[4];  // i2s_ch sel
} algo_t;
typedef struct{
  char  ch[4];
}csk_adc_t;
#endif
static csk_adc_t     csk_adc;

static down_cmd_pack_u u_send_cmd_pack __attribute__((aligned(32))) = {{0}};
static cmd_cst_kw_t _cst_kw;
static algo_t s_algo __attribute__((aligned(32))) = {0};

static OS_Thread_t i2s_pcm_read_task_handle ;
static OS_Thread_t i2s_pcm_send_task_handle ;
static OS_Thread_t aiui_wakeup_task_handle ;
static OS_Thread_t pvCreatedTask_Togg;


#if 1
listen_error_e
lj_listen_algo_i2s_ch_sel(uint16_t channel_mask, int wait_ms)
{
	for (int i = 0; i < 4; i++) {
		s_algo.i2s_ch[i] = (uint8_t)(channel_mask >> ((3 - i) * 4) & 0x000f);
		if (s_algo.i2s_ch[i] > 8) {
			//ALGO_LOGE("algo i2s_ch argv error：%d", s_algo.i2s_ch[i]);
			s_algo.i2s_ch[i] = 0;
			return e_listen_error_invalid;
		}
	}
	
	return e_listen_error_success;
}
#endif


#if 1
void
lj_send_proc_esr(algo_config_type_e e_algo_config)
{
    //printf("\n-------e_algo_config=%d--------------",e_algo_config);
	switch (e_algo_config) {
		case e_algo_init:
			break;

		case e_algo_start:
			u_send_cmd_pack.cmd_esr.cmd = e_cmd_esr;
#ifdef USE_EVB_CSK4002
			u_send_cmd_pack.cmd_esr.voice_id[0] = 0;
			u_send_cmd_pack.cmd_esr.voice_id[1] = 0;
#else
			u_send_cmd_pack.cmd_esr.voice_id = 0;
#endif
            s_algo.mode=3;
			u_send_cmd_pack.cmd_esr.mode = 3;//s_algo.mode;
			u_send_cmd_pack.cmd_esr.beam = 1;  // if esr then beam always 1
			u_send_cmd_pack.cmd_esr.loop = 1;  // always loop
			u_send_cmd_pack.cmd_esr.timeout = 10;  // always wait	//TODO

#ifdef USE_EVB_CSK4002
			pack_send(0, (void *)&u_send_cmd_pack, 5);
#else
			pack_send(0, (void *)&u_send_cmd_pack, 4);
#endif
			break;


		case e_algo_stop:
			u_send_cmd_pack.cmd_stop.cmd = e_cmd_stop;
			pack_send(0, (void *)&u_send_cmd_pack, 1);
			break;
		case e_algo_deinit:
			break;
		case e_algo_i2s_ch_sel:
			u_send_cmd_pack.cmd_i2s_ch_sel.cmd = e_cmd_i2s_ch_sel;
			//printf("\n------e_algo_i2s_ch_sel----%d---%d---%d-----%d---\n",s_algo.i2s_ch[0],s_algo.i2s_ch[1],s_algo.i2s_ch[2],s_algo.i2s_ch[3]);
			for (int i = 0; i < 4; i++)
				u_send_cmd_pack.cmd_i2s_ch_sel.data[i] = s_algo.i2s_ch[i];
			pack_send(0, (void *)&u_send_cmd_pack, 5);
			break;

		case e_algo_heartbeat:
			//printf("[ALGO:%s:%d] e_algo_heartbeat.\n", __FUNCTION__, __LINE__);
			u_send_cmd_pack.cmd_heartbeat.cmd = e_cmd_heartbeat;
			pack_send(0, (void *)&u_send_cmd_pack, 1);
			break;
#if 0

//		case e_algo_i2s_test:
//			u_send_cmd_pack.cmd_i2s_test_mode.cmd = e_cmd_i2s_test_mode;
//			u_send_cmd_pack.cmd_i2s_test_mode.opt = 0x01;
//			pack_send(UART_COM_ALGO, (void *)&u_send_cmd_pack, 2);
//			break;
		case e_algo_version_query:
			u_send_cmd_pack.soft_version.cmd = e_cmd_version_query;
			pack_send(0, (void *)&u_send_cmd_pack, 1);
			break;
		case e_algo_all_version_query:
			u_send_cmd_pack.all_version.cmd = e_cmd_all_ver_query;
			u_send_cmd_pack.all_version.type = version_query_all;
			pack_send(0, (void *)&u_send_cmd_pack, 2);
			break;
		case e_algo_cst_kw:
			u_send_cmd_pack.cst_kw.cmd = e_cmd_custom_keyword;
			u_send_cmd_pack.cst_kw.type = cst_kw_type_wakeup;
			u_send_cmd_pack.cst_kw.operation = cst_kw_op_replace;
			memset(u_send_cmd_pack.cst_kw.keys_state, 0, CST_KEYS_STATE_MAX_SIZE);
			memset(u_send_cmd_pack.cst_kw.keys_txt, 0, CST_KEYS_TXT_MAX_SIZE);
			strcpy(u_send_cmd_pack.cst_kw.keys_state, _cst_kw.keys_state);
			strcpy(u_send_cmd_pack.cst_kw.keys_txt, _cst_kw.keys_txt);
			ALGO_LOGI("keys_txt[%d]=%s", strlen(u_send_cmd_pack.cst_kw.keys_txt), u_send_cmd_pack.cst_kw.keys_txt);
			ALGO_LOGI("keys_state[%d]=%s", strlen(u_send_cmd_pack.cst_kw.keys_state), u_send_cmd_pack.cst_kw.keys_state);
			pack_send(0, (void *)&u_send_cmd_pack, sizeof(cmd_cst_kw_t));
			break;
#endif
		case e_algo_adc_set:
		  u_send_cmd_pack.adc_set.cmd = e_cmd_adc_set;
		  csk_adc.ch[0]=0x09;
		  csk_adc.ch[1]=0x09;
		  csk_adc.ch[2]=0x04;
		  csk_adc.ch[3]=0x04;
		  memcpy(u_send_cmd_pack.adc_set.ch,csk_adc.ch,4);
		  pack_send(0, (void *)&u_send_cmd_pack, 5);
		  break;

		default:
			break;
	}
}
#endif


static struct pcm_config test_config = {
    .channels = 1,
    .rate = 16000,
    .format = PCM_FORMAT_S16_LE,
    .period_count = 2,
    .period_size = 160,//320,
};


int audio_record_start( void )
{
	int ret = 0;
	//struct pcm_config pcm_cfg;


	//lj_send_proc_esr(e_algo_adc_set);
	//lj_listen_algo_i2s_ch_sel(4739,5);	
    //lj_send_proc_esr(e_algo_i2s_ch_sel);
    //lj_send_proc_esr(e_algo_start);
	

#if 1
		uint32_t param1[] = {
				[0] = (0x00 << 24) | (0x00 << 16) | (0x20 << 8) |
					  (0x02 << 0),	// loop_back_en, pcm_frame_mode, slot_width, mclk_div
				[1] = (I2S_CHN_CNT + 1) / 2 * 32,  // lrck_period
				[2] = (I2S_SAMP_RATE % 1000) ? 22579200 : 24576000	// daudio_clk_freq
		};
		audio_maneger_ioctl(
				I2S_SND_CARD, PLATFORM_IOCTL_HW_CONFIG, param1, sizeof(param1) / sizeof(param1[0]));
		
		uint32_t param2[] = {
				[0] = (RX_OVERRUN_THRESHOLD << 16)	// rx_overrun_threshold, tx_underrun_threshold
		};
		audio_maneger_ioctl(
				I2S_SND_CARD, PLATFORM_IOCTL_SW_CONFIG, param2, sizeof(param2) / sizeof(param2[0]));
		
		struct pcm_config pcm_cfg = {.rate = I2S_SAMP_RATE,
				.channels = I2S_CHN_CNT,
				.format = I2S_BIT_WIDTH,
				.period_count = 2,
				.period_size = I2S_SAMP_CNT};
		ret = snd_pcm_open(I2S_SND_CARD, PCM_IN, &pcm_cfg);
		

#endif

	if (ret != 0) {
		return -1;
	}
#ifdef NO_USE_PLAY
	snd_pcm_open(AUDIO_SND_CARD_DEFAULT, PCM_OUT, &test_config);
#endif
	return 0;
}

lj_aud_i2s_dat *raddr;
static int
lj_i2s_pcm_read(void)
{

	raddr = &i2sCache->rbuf[i2sCache->pos++ % rec_i2s_buf_max_len];
	int len = snd_pcm_read(I2S_SND_CARD, raddr, sizeof(lj_aud_i2s_dat));
	//printf("#");
	//printf("%x%x%x%x,%x%x%x%x",addr[0][0],addr[0][1],addr[0][2],addr[0][3],addr[0][4],addr[0][5],addr[0][6],addr[0][7]);
	if (sizeof(lj_aud_i2s_dat) == len) {
		return HAL_OK;
	} else {
		printf("i2s read fial...\n");
		return HAL_ERROR;
	}


}


#define I2S_BUF_LEN		2560
extern int aiui_get_state(void);
extern void aiui_audio_start(void);
extern int
record_i2s_pcm_read(void);
//extern void aiui_audioplay_setState(int var);

void aiui_set_wakeup(int var)
{
	s_aiui_ready = var;

}

int aiui_get_wakeup(void)
{
	return s_aiui_ready;
}

void aiui_wakeup(void)
{
	aiui_all_param_init();
    aiui_set_wakeup(false);	
	aiui_setcontinue_playtag(false);
	Set_LastGuardStatus(false);
	#if 0//def NOT_CONFIG_4002
	lj_send_proc_esr(e_algo_i2s_ch_sel);
	#endif
	//lj_send_proc_esr(e_algo_stop); 
    //do{
	//	OS_MSleep(20);
	//	//printf("wait tone complent.......\n");
	//}while(get_play_status() == 0);

	if( !is_wifi_connect() )
	{	    
		//user_soundplayer_play( TONE_ID_18 );
		return;
	}
    printf("---------aiui_wakeup-----------\n");
#ifndef NO_USE_PLAY
	//lj_send_proc_esr(e_algo_adc_set);
	//lj_listen_algo_i2s_ch_sel(4739,5);	
    //lj_send_proc_esr(e_algo_i2s_ch_sel);
    //lj_send_proc_esr(e_algo_start);    
	aiui_audio_start();
#else
    aiui_audio_stop();
    audio_record_start();
	aiui_audio_start();
#endif
}

__nonxip_text
void i2s_pcm_read_task(void *arg)
{
#ifndef NO_USE_PLAY
    audio_record_start();
	aiui_set_wakeup(0);
#endif
	while(1)
	{  
		#if( ENABLE_RECORD )
		if( ((aiui_get_state() == 1)&&(get_play_status() == 1)) || get_record_status()  )
		#else
		if( (aiui_get_state() == 1)&&(get_play_status() == 1) )
		#endif
		{
			lj_i2s_pcm_read();
			//OS_MSleep(10);
		}
		else
		{
			OS_MSleep(20);
		}
	}
}
__nonxip_text
void i2s_pcm_send_task(void *arg)
{
	lj_aud_i2s_dat *addr = NULL;
	while(1)
	{
		#if( ENABLE_RECORD )
		if( ( (aiui_get_state()==1)&& get_play_status() ) || get_record_status() )
		#else
		if( (aiui_get_state()==1)&& get_play_status() )
		#endif
		{

		    //printf("send:%d,read=%d  ",i2sCache->cnt,i2sCache->pos);
			if(i2sCache->cnt >= i2sCache->pos)
			{
				///printf("#");//
				OS_MSleep(1);
			}else{     
			    if((i2sCache->pos-i2sCache->cnt)>= 5)//rec_i2s_buf_max_len
			    	{
						i2sCache->cnt += 2;//rec_i2s_buf_max_len
			    	}
		    	addr = &i2sCache->rbuf[i2sCache->cnt++%rec_i2s_buf_max_len];
	            //printf("*");
			    //printf("\nsrc:%4x %4x %4x %4x,%4x %4x %4x %4x",addr[0][0],addr[0][1],addr[0][2],addr[0][3],addr[0][4],addr[0][5],addr[0][6],addr[0][7]);
				for (int i = 0; i < I2S_SAMP_CNT; i++) {
					i2sCache->aud_app_buf[0][i] = (*addr)[i][0] >> 16;
					i2sCache->aud_app_buf[1][i] = (*addr)[i][2] >> 16;
					i2sCache->aud_app_buf[2][i] = (*addr)[i][1] >> 16;  // 32-bit 4 通道经过 I2S 传输后，1/2/3/4 会变成 1/3/2/4
					i2sCache->aud_app_buf[3][i] = (*addr)[i][3] >> 16;
				}	
				//printf("\ndes:%4x %4x %4x %4x,%4x %4x %4x %4x",aud_app_buf[0][0],aud_app_buf[1][1],aud_app_buf[2][2],aud_app_buf[3][3],aud_app_buf[0][4],aud_app_buf[1][5],aud_app_buf[2][6],aud_app_buf[3][7]);
				listen_record_data_t i2s_record = {.ch1 = (short *)i2sCache->aud_app_buf[0],
												   .ch2 = (short *)i2sCache->aud_app_buf[1],
												   .ch3 = (short *)i2sCache->aud_app_buf[2],
												   .ch4 = (short *)i2sCache->aud_app_buf[3]};
				#if( ENABLE_RECORD )
				if( (aiui_get_state()==1)&&get_play_status() )
				{
					aiui_audio_send((const char *)i2s_record.ch3,320);
				}
				if( get_record_status() )
				{
					listenai_tcp_upload_audio( &i2s_record );
				}
				#else
				aiui_audio_send((const char *)i2s_record.ch3,320);
				#endif
			}		
		}
		else
			{
				OS_MSleep(20);
			}

	}
}

#ifdef __TEST_OS__
int  test_thread_flag=0;
extern void heap_free_mem_print(void);
void vAppTask_DebugInfo(void *arg)
{
	static int cnt=0;
	while(1)
	{
		//static char InfoBuffer[512] = {0};
		//vTaskList((char *) &InfoBuffer);
		//printf("\r\n%s\r\n", InfoBuffer); 
		cnt++;
		if(cnt >= 30)
			{
			break;
			}
        if(cnt == 25)
			heap_free_mem_print();
		printf("==========test========\n");
		OS_MSleep(1000);
		
	}
	printf("==========delete thread========\n");
	test_thread_flag=1;
	heap_free_mem_print();
	//OS_ThreadDelete(NULL);
	//OS_ThreadDelete(&pvCreatedTask_Togg);
	pthread_exit(NULL);
	pthread_exit(NULL);
	//pthread_join(&pvCreatedTask_Togg,NULL);
	//heap_free_mem_print();
	//OS_ThreadCreate(&pvCreatedTask_Togg, "display_size",  vAppTask_DebugInfo, NULL,2,8192);
}
#endif

void aiui_wakeup_task(void *arg)
{
	static int cnt=0;
	while(1)
	{
		if(aiui_get_wakeup())
	    	aiui_wakeup();
		else
			OS_MSleep(20);

		if(aiui_get_state())
		{
			cnt++;
			if(cnt >= 500)
				aiui_all_param_init();
		}else
			cnt=0;

#ifdef __TEST_OS__
		if(test_thread_flag)
		{
		//test_thread_flag=0;
		cnt++;
		if((cnt%50) == 0)
		heap_free_mem_print();
		//printf("----------before---------\n");
		//heap_free_mem_print();
		//OS_ThreadCreate(&pvCreatedTask_Togg, "display_size",  vAppTask_DebugInfo, NULL,2,8192);
		//pthread_create(pvCreatedTask_Togg, NULL, start_routine, NULL);
		//heap_free_mem_print();
		//printf("----------endif---------\n");

		}
#endif			
		
	}
}

void xr872_recive_to_4002_pro(uint8_t *buf, uint16_t len)
{
    //uint8_t temp[10]={0};
	return;
	switch(buf[2])
	{
		case 0x0b:
			{
				switch(buf[4])
				{
					case e_algo_init:
						lj_send_proc_esr(e_algo_adc_set);
						printf("--------807->4002    again---------");
					    OS_MSleep(100);
					    lj_send_proc_esr(e_algo_start);
						printf("--------807->4002    start---------");
						break;

						default:
							break;
				}
			}
			break;
						
			default:break;
	}

}


void user_i2s_pcm_init(void)
{
#ifdef NOT_CONFIG_4002    		
    lj_listen_algo_i2s_ch_sel(0x1283,5);//lj_listen_algo_i2s_ch_sel(4739,5);//0x1256	
	lj_send_proc_esr(e_algo_adc_set);	
    lj_send_proc_esr(e_algo_i2s_ch_sel);
    lj_send_proc_esr(e_algo_start);    
#endif
    //printf("---------config 1283-----------\n");
	//lj_listen_algo_i2s_ch_sel(0x1283,5);//0x1283//0x1256     
	aiui_i2s_cache_init();
	OS_ThreadCreate( &i2s_pcm_read_task_handle,"i2s_pcm_read_task",i2s_pcm_read_task,NULL,5,4096 );//5
	OS_ThreadCreate( &i2s_pcm_send_task_handle,"i2s_pcm_send_task",i2s_pcm_send_task,NULL,5,4096 );
	OS_ThreadCreate( &aiui_wakeup_task_handle,"aiui_wakeup_task",aiui_wakeup_task,NULL,2,4096 );
#ifdef __TEST_OS__
	//printf("----------before---------\n");
	//heap_free_mem_print();
	//OS_ThreadCreate(&pvCreatedTask_Togg, "display_size",  vAppTask_DebugInfo, NULL,2,8192);
	//pthread_create(&pvCreatedTask_Togg, NULL, vAppTask_DebugInfo, NULL);
	//heap_free_mem_print();
	//printf("----------endif---------\n");
#endif
}




