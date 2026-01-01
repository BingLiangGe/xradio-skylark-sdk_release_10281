/*
 * audio_record.c
 *
 *  Created on: 2023年2月27日
 *      Author: Administrator
 */
#include "audio_record.h"
#include "driver/chip/hal_snd_card.h"
#include "audio/pcm/audio_pcm.h"

#include "kernel/FreeRTOS/FreeRTOSv10.2.1/FreeRTOS.h"
#include "kernel/FreeRTOS/FreeRTOSv10.2.1/queue.h"
#include "audio/manager/audio_manager.h"
#include "audio/pcm/audio_pcm.h"

//#include "kernel/os/os_queue.h"

#define I2S_SAMP_CNT (160)
#define I2S_SAMP_RATE (16000)
#define I2S_CHN_CNT (4)
#define I2S_BIT_WIDTH (PCM_FORMAT_S32_LE)
#define I2S_DRV_BUF_CNT (4)
#define I2S_SND_CARD (SND_CARD_3)
#define RX_OVERRUN_THRESHOLD (0x100)
#define I2S_QUE_CNT (10)
#define CHANNELS_NUMS (4)
#define DELAY_COUNT (3)

typedef uint32_t aud_i2s_dat[I2S_SAMP_CNT][I2S_CHN_CNT];
typedef uint16_t aud_app_dat[I2S_CHN_CNT][I2S_SAMP_CNT];
typedef struct {
	aud_i2s_dat *rbuf;
	uint32_t cnt;
	uint32_t pos;
} i2s_fifo_t;
typedef enum { e_i2s_init, e_i2s_deinit, e_i2s_start, e_i2s_stop } i2s_record_e;

typedef struct {i2s_record_e msg;} i2s_record_msg_t;

static bool ch_test_flag[CHANNELS_NUMS] = { false };
static aud_i2s_dat aud_drv_buf[I2S_DRV_BUF_CNT] __attribute__((aligned(4))) = {{{0}}};
static aud_app_dat aud_app_buf __attribute__((aligned(4))) = {{0}};
static i2s_fifo_t i2s_block_buf __attribute__((aligned(4))) = {.cnt = sizeof(aud_drv_buf) / sizeof(aud_drv_buf[0]), .pos = 0, .rbuf = &aud_drv_buf[0]};


static volatile i2s_record_e status = e_i2s_deinit;
static xQueueHandle i2s_dat_que = NULL;
static xQueueHandle i2s_msg_que = NULL;


int audio_maneger_ioctl0(Snd_Card_Num card_num, Snd_Card_Ioctl_Cmd cmd, uint32_t cmd_param[], uint32_t cmd_param_len)
{
	return HAL_SndCard_Ioctl(card_num, cmd, cmd_param, cmd_param_len);
}

struct pcm_config config;

int record_i2s_open(void)
{
	uint32_t param1[] = {
			[0] = (0x00 << 24) | (0x00 << 16) | (0x20 << 8) |
				  (0x02 << 0),  // loop_back_en, pcm_frame_mode, slot_width, mclk_div
			[1] = (I2S_CHN_CNT + 1) / 2 * 32,  // lrck_period
			[2] = (I2S_SAMP_RATE % 1000) ? 22579200 : 24576000  // daudio_clk_freq
	};
	audio_maneger_ioctl(I2S_SND_CARD, PLATFORM_IOCTL_HW_CONFIG, param1, sizeof(param1) / sizeof(param1[0]));

	uint32_t param2[] = {[0] = (RX_OVERRUN_THRESHOLD << 16) };// rx_overrun_threshold, tx_underrun_threshold
	audio_maneger_ioctl(I2S_SND_CARD, PLATFORM_IOCTL_SW_CONFIG, param2, sizeof(param2) / sizeof(param2[0]));

	struct pcm_config pcm_cfg = {.rate = I2S_SAMP_RATE,
			.channels = I2S_CHN_CNT,
			.format = I2S_BIT_WIDTH,
			.period_count = 2,
			.period_size = I2S_SAMP_CNT};

	int ret = snd_pcm_open(I2S_SND_CARD, PCM_IN, &pcm_cfg);

    config.channels = 1;
    config.format = PCM_FORMAT_S16_LE;
    config.period_count = 2;
    config.period_size = 1600;
    config.rate = 16000;
    snd_pcm_open( SND_CARD_0, PCM_OUT, &config );


	if (!ret) return HAL_OK;
	printf("snd_pcm_open(%d)", ret);


	return HAL_ERROR;
}

static int record_i2s_close(void)
{
	if (snd_pcm_close(I2S_SND_CARD, PCM_IN)) {
		printf("Snd pcm close Fail..\n");
		return HAL_ERROR;
	}
	return HAL_OK;
}
uint16_t guiRecordTime = 0;
uint16_t sidx = 0;
uint32_t chsBuf[160][4] ={{0}};
uint16_t isbuf[1600] = {0};

void listen_record_start(void);
void listen_record_stop(void);
static int record_i2s_pcm_read(void)
{
	//aud_i2s_dat *addr = &i2s_block_buf.rbuf[i2s_block_buf.pos++ % i2s_block_buf.cnt];
	int len = snd_pcm_read(I2S_SND_CARD, chsBuf, sizeof(chsBuf));
	for (int i = 0; i < I2S_SAMP_CNT; i++)
	{
		if( sidx<1600 )
		{
			isbuf[sidx] = (uint16_t)(chsBuf[i][2] >> 16);
			sidx++;
		}
		//aud_app_buf[0][i] = (uint16_t)(chsBuf[i][0] >> 0);
		//aud_app_buf[1][i] = (uint16_t)(chsBuf[i][2] >> 0);
		//aud_app_buf[2][i] = (uint16_t)(chsBuf[i][1] >> 0);  // 32-bit 4 通道经过 I2S 传输后，1/2/3/4 会变成 1/3/2/4
		//aud_app_buf[3][i] = (uint16_t)(chsBuf[i][3] >> 0);
	}

/*	int j,k;
	for( j=0;j<1;j++ )
	{
		for(k=0;k<4;k++)
		{
			printf( "%08x ",(chsBuf[j][k]) );
		}
		//printf( "\n");
	}
	printf("\n");*/

	//memcpy( isbuf,(uint8_t *)aud_app_buf[0],160*2);
//
	//aiui_audio_send( isbuf,160*4*4 );
	//snd_pcm_write(SND_CARD_0, pcm_buf, act_read);

	/*if( get_timetick_span(guiRecordTime)>300 )
	{
		int j,k;
		printf("\n");
		for( j=0;j<160;j++ )
		{
			for(k=0;k<4;k++)
			{
				printf( "%08x ",(chsBuf[j][k]) );
			}
			printf( "\n");
		}
		printf("\n");
		guiRecordTime = get_user_timetick();
	}*/
	if (sizeof(aud_i2s_dat) == len)
	{
		if( sidx==1600 )
		{
			sidx++;
			BaseType_t ret = xQueueSend(i2s_dat_que, &isbuf, 0);
			//printf(".");
		}
		return HAL_OK;
	} else {
		//I2S_LOGE("snd_pcm_read()fail.@rec_len=%d\n", len);
		return HAL_ERROR;
	}
}



void record_task_proc(void *argv)
{
	//int ret = 0;
	int waitms ;
	bool start_flag = false;
	i2s_record_msg_t msg = {0};

	while (1)
	{
		waitms = portMAX_DELAY;
		if (start_flag)
		{
			record_i2s_pcm_read();
			//I2S_APP_ASSERT(0 == ret, "[record_i2s_pcm_read](%d)\n", ret);
			waitms = 0;
		}
		BaseType_t msg_ret = xQueueReceive(i2s_msg_que, &msg, waitms);
		if (pdPASS == msg_ret) {
			switch (msg.msg)
			{
				case e_i2s_init:
					status = e_i2s_init;
					break;
				case e_i2s_deinit:
					taskENTER_CRITICAL();
					status = e_i2s_deinit;
					taskEXIT_CRITICAL();
					break;
				case e_i2s_start:
					if (!start_flag)
					{
						record_i2s_open();
						xQueueReset(i2s_dat_que);
					}
					start_flag = true;
					status = e_i2s_start;
					printf("get start record cmd...\n");
					break;
				case e_i2s_stop:
					if (start_flag)
					{
						record_i2s_close();
					}
					printf("get stop record cmd...\n");
					start_flag = false;
					status = e_i2s_stop;
					break;
				default:break;
			}
		}
	}
	vTaskDelete(NULL);
}

void listen_record_stop(void)
{
	i2s_record_msg_t msg = {.msg = e_i2s_stop};
	BaseType_t ret = xQueueSend(i2s_msg_que, &msg, 0);
	if(ret !=pdPASS )
	{
		printf("stop record fial\n");
	}
}

void listen_record_start(void)
{
	guiRecordTime = get_user_timetick();
	i2s_record_msg_t msg = {.msg = e_i2s_start};
	BaseType_t ret = xQueueSend(i2s_msg_que, &msg, 0);
	if(ret !=pdPASS )
	{
		printf("start record fial\n");
	}else
	{
		printf("start record ...\n");
	}
}

void record_cb_task_proc(void *argv)
{
	BaseType_t data_ret;
	while (1)
	{
		uint8_t *addr = NULL;
		data_ret = xQueueReceive(i2s_dat_que, &addr, 30);
		if (pdPASS == data_ret)
		{
			snd_pcm_write(SND_CARD_0, isbuf, sizeof(isbuf));
			sidx = 0;
			printf("-");
		}
	}
}

static OS_Thread_t record_thread_handle;
static OS_Thread_t record_cb_thread_handle;
void user_record_init(void)
{
	i2s_dat_que = xQueueCreate(I2S_QUE_CNT, sizeof(uint32_t *));
	i2s_msg_que = xQueueCreate(I2S_QUE_CNT, sizeof(i2s_record_msg_t));
	OS_ThreadCreate( &record_thread_handle,"record_task_proc",record_task_proc,NULL,2,6144 );
	OS_ThreadCreate( &record_cb_thread_handle,"record_cb_task_proc",record_cb_task_proc,NULL,2,6144 );
	//QueueHandle_t i2s_msg_que = xQueueCreate(I2S_QUE_CNT, 4 );
}

