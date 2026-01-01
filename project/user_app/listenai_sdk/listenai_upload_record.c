/*
 * listenai_upload_record.c
 *
 *  Created on: 2023年3月17日
 *      Author: Administrator
 */

#include "listenai_upload_record.h"
#include "evs_log.h"
#include "stdlib.h"
#include "lwip/inet.h"
#include "lwip/sockets.h"
#include "sys/types.h"
#include "stdbool.h"
#include "listenai_common.h"
#include "private_ring_buffer.h"
#include "audio_play.h"
#include "common/cmd/cmd.h"
//#include "modules/listenai_evs/evs_timer.h"

//#define LISTENAI_UPLOAD_IP "10.3.110.96" //需要根据服务端地址修改
#define LISTENAI_UPLOAD_PORT 8888
#define LISTENAI_UPLOAD_TIME_OUT 10

#define LISTENAI_UPLOAD_MAX_MSG_LEN 1024

#define TAG "listenai-upload"


#define DATA_QUE_CNT 10
#define SAMPLE_SIZES 320
#define CHANNEL_NUM 4

#define RING_BUF_SIZE (1024*512)

//#define UPLOAD_TEST
typedef struct {
    char ch[SAMPLE_SIZES];
	uint32_t len;
} audio_info_t;

int m_sockfd;
struct sockaddr_in serv_addr;
bool m_socket_isInited = false;
static int ch_num = -1;
static bool upload_running = false;
static char __psram_data frame_buf[1280];
static char __psram_data frame_temp[1280];
static long s_send_buffer_size = -1;


static struct private_ring_buffer* send_ring_buf;
static unsigned char *ring_buffer_rom = NULL;

uint8_t gucRecordStatus = 0;

uint8_t get_record_status(void)
{
	return gucRecordStatus ;
}
static void task_upload_audio(void *argv)
{
    LOGE(TAG, "task_upload_audio thread enter...\n");
    int ret = -1;
    upload_running = true;
    BaseType_t data_ret;
    #if !FRAME_DEABUG
    int count = 0;
    uint32_t audio_trans_count = 0;  //音频读取进度
    int frame = 0;
    int dstIndex = 0, srcIndex = 0;
    #endif
    int waitms = portMAX_DELAY;
    audio_info_t audio={0};
    cmd_heap_exec("space");
    unsigned char send_buf[SAMPLE_SIZES];
    int len = 0;
    long send_buffer_size = 0L;

    while(upload_running)
    {
        if(ch_num != 5)
        {
            if (private_ring_buffer_len(send_ring_buf) >= SAMPLE_SIZES)
            {
				len = private_ring_buffer_get(send_ring_buf, send_buf, SAMPLE_SIZES);
                ret = write(m_sockfd, send_buf, SAMPLE_SIZES);
                if (s_send_buffer_size >= 0)
                {
                    send_buffer_size += len;
                    if (send_buffer_size >= s_send_buffer_size)
                    {
                        upload_running = false;
                        break;
                    }
                }
                if(SAMPLE_SIZES != ret)
                {
                    LOGE(TAG, "ch[%d] loss data ret=%d...\n", ch_num, ret);
                }
            }else
            {
                OS_MSleep(100);
            }
        }else{
            int ring_buffer_len=private_ring_buffer_len(send_ring_buf);

            //LOGE(TAG, "ring_buffer_len %d",ring_buffer_len);
            if ( ring_buffer_len >= SAMPLE_SIZES*CHANNEL_NUM)
            {
				len = private_ring_buffer_get(send_ring_buf, frame_temp, SAMPLE_SIZES);
                len = private_ring_buffer_get(send_ring_buf, frame_temp+1*SAMPLE_SIZES, SAMPLE_SIZES);
                len = private_ring_buffer_get(send_ring_buf, frame_temp+2*SAMPLE_SIZES, SAMPLE_SIZES);
                len = private_ring_buffer_get(send_ring_buf, frame_temp+3*SAMPLE_SIZES, SAMPLE_SIZES);

                audio_trans_count = 0;
                char *ch1 = &frame_temp[audio_trans_count];
                audio_trans_count += SAMPLE_SIZES;
                char *ch2 = &frame_temp[audio_trans_count];
                audio_trans_count += SAMPLE_SIZES;
                char *ch3 = &frame_temp[audio_trans_count];
                audio_trans_count += SAMPLE_SIZES;
                char *ch4 = &frame_temp[audio_trans_count];
                audio_trans_count += SAMPLE_SIZES;

                dstIndex = 0;
                srcIndex = 0;
                for (frame = 0; frame < 160; frame++) {
                    srcIndex = frame * 2;
                    dstIndex = frame * 8;
                    memcpy(frame_buf + dstIndex, ch1 + srcIndex, 2);
                    memcpy(frame_buf + dstIndex + 2, ch2 + srcIndex, 2);
                    memcpy(frame_buf + dstIndex + 4, ch3 + srcIndex, 2);
                    memcpy(frame_buf + dstIndex + 6, ch4 + srcIndex, 2);
                }
                ret = write(m_sockfd, frame_buf, SAMPLE_SIZES*CHANNEL_NUM); printf(".");
                if(SAMPLE_SIZES*CHANNEL_NUM != ret) {
                    LOGE(TAG, "ch[%d] loss data ret=%d...\n", ch_num, ret);
                }
                if (s_send_buffer_size >= 0) {
                    send_buffer_size += SAMPLE_SIZES*CHANNEL_NUM;
                    if (send_buffer_size >= s_send_buffer_size) {
                        upload_running = false;
                        break;
                    }
                }
            } else {
                OS_MSleep(100);
            }
        }
    }

    LOGE(TAG, "task_upload_audio thread delete...\n");
    ret = close(m_sockfd);

    if (NULL != send_ring_buf) {
		private_ring_buffer_free(send_ring_buf);
	}

    if(ring_buffer_rom != NULL) {
        psram_free(ring_buffer_rom);
        ring_buffer_rom = NULL;
    }
    LOGD(TAG, "close: %d", ret);
    m_socket_isInited = false;
	vTaskDelete(NULL);
}

int listenai_upload_init(char *ip, int port)
{
    if (m_socket_isInited)
    {
        return 0;
    }
   // int recvbytes;
    LOGD(TAG, "listenai_upload_init!");
    if ((m_sockfd = socket(AF_INET, SOCK_STREAM, 0)) == -1) {
        LOGE(TAG, "socket error!");
        return -1;
    }
    bzero(&serv_addr,sizeof(serv_addr));
    serv_addr.sin_family        = AF_INET;
    serv_addr.sin_port          = htons(port);
    serv_addr.sin_addr.s_addr   = inet_addr(ip);

    printf("port=%d %x\n",serv_addr.sin_port ,serv_addr.sin_addr.s_addr);

    if (connect(m_sockfd, (struct sockaddr *)&serv_addr,sizeof(struct sockaddr)) == -1) {
        LOGE(TAG, "connect error!");
        return -1;
    }
    m_socket_isInited = true;

    //crate task to send audio
    int ret = xTaskCreate(task_upload_audio, "task_upload_audio", 1024, NULL, 12, NULL);
    LISTEN_APP_ASSERT(pdPASS == ret, "[record task]xTaskCreate(%ld)\n", ret);

    return 0;
}


static void listen_upload_record_callback(listen_record_data_t *audio)
{
    if (!m_socket_isInited)
    {
        // LOGE(TAG, "socket not init");
        return;
    }
   // LOGE(TAG, "listen_upload_record_callback !");
    int ret = -1;

    if(ch_num != 5) {
        if(send_ring_buf != NULL) {
            if (private_ring_buffer_len(send_ring_buf) > (RING_BUF_SIZE-SAMPLE_SIZES)) {
                //LOGE(TAG, "loss data ch=%d...", ch_num);
            } else {
                ret = private_ring_buffer_put(send_ring_buf, audio->ch1, SAMPLE_SIZES);
            }
        }
    }else
    {
        if(send_ring_buf != NULL)
        {
            if (private_ring_buffer_len(send_ring_buf) > (RING_BUF_SIZE-SAMPLE_SIZES*CHANNEL_NUM))
            {
                //LOGE(TAG, "loss data ch=%d...", ch_num);
            } else
            {
                ret = private_ring_buffer_put(send_ring_buf, audio->ch1, SAMPLE_SIZES);
                ret = private_ring_buffer_put(send_ring_buf, audio->ch2, SAMPLE_SIZES);
                ret = private_ring_buffer_put(send_ring_buf, audio->ch3, SAMPLE_SIZES);
                ret = private_ring_buffer_put(send_ring_buf, audio->ch4, SAMPLE_SIZES);
                printf(".");

            }
        }
    }
}


int listenai_upload_record_start(char *host, int duration, int ch)
{
    if(NULL == host) return -1;

    if(ch > 0) {
        ch_num = ch;
    }

    ring_buffer_rom = (unsigned char *)psram_malloc(RING_BUF_SIZE);
    if (NULL == ring_buffer_rom) {
        LOGE(TAG, "ring_buffer record psram_malloc err");
        return -1;
    }
	  send_ring_buf = private_ring_buffer_init(ring_buffer_rom, RING_BUF_SIZE);

    if (!m_socket_isInited)
    {
        int ret=listenai_upload_init(host, LISTENAI_UPLOAD_PORT);
        if(ret==-1)
        {
        	psram_free(ring_buffer_rom);
        	return -1;
        }
    }

    if (ch == 5) {
        s_send_buffer_size = duration * 1280 * 100;
    } else {
        s_send_buffer_size = duration * 320 * 100;
    }
    gucRecordStatus = 1;
    OS_Sleep(1);

    return 0;
}

int listenai_upload_record_stop()
{
    upload_running = false;
    gucRecordStatus = 0;
    if (m_socket_isInited)
    {
        m_socket_isInited = false;
    }
    return 0;
}

void listenai_tcp_upload_audio(listen_record_data_t *audio)
{
    listen_upload_record_callback(audio);
}

extern void aiui_wakeup(void);
static enum cmd_status cmd_upload_record_start(char *cmd)
{
	printf("cmd=%s\n", cmd);
  aiui_wakeup();

	CMD_ARG arg = {0};
	char *host = NULL;
	int duration = -1;
	int ch = -1;
    arg.argc = cmd_parse_argv(cmd, arg.argv, cmd_nitems(arg.argv));
    if (arg.argc < 1) {
        CMD_ERR("invalid index...\n");
        return CMD_STATUS_INVALID_ARG;
    } else {
		for(int i=0;i<arg.argc;i++)
		{
			printf("arg.argv[%d]=%s %s\n",i, arg.argv[i],arg.argv[i+1]);
			if(!strcmp("-c", arg.argv[i])) {
				i++;
				char *value = arg.argv[i];
				ch = atoi(value);
				printf("ch=%d\n",ch);
			} else if(!strcmp("-h", arg.argv[i])) {
				i++;
				host = arg.argv[i];
				printf("host=%s\n",host);
			} if(!strcmp("-t", arg.argv[i])) {
				i++;
				duration = atoi(arg.argv[i]);
				printf("duration=%d\n",duration);
			} else {
				//printf("%d %s\n",i,arg.argv[i]);
 				//CMD_ERR("invalid index\n");
			}
		}
		printf("host=%s,duration=%d,ch=%d\n",host, duration, ch);OS_MSleep(5);
		listenai_upload_record_start(host, duration, ch);
	}

    return CMD_STATUS_OK;
}
static enum cmd_status cmd_upload_record_stop(char *cmd)
{
	listenai_upload_record_stop();
    return CMD_STATUS_OK;
}

static const struct cmd_data upload_record_cmds[] = {
		{"start", cmd_upload_record_start},
		{"stop", cmd_upload_record_stop}
};

enum cmd_status cmd_listen_upload_record_exec(char *cmd)
{
	return cmd_exec(cmd, upload_record_cmds, cmd_nitems(upload_record_cmds));
}


static enum cmd_status cmd_playtone(char *cmd)
{
	CMD_ARG arg = {0};
	arg.argc = cmd_parse_argv(cmd, arg.argv, cmd_nitems(arg.argv));
	if (arg.argc < 1)
	{
		CMD_ERR("invalid index\n");
		return CMD_STATUS_INVALID_ARG;
	}

	char *tone_id_str = arg.argv[0];
	uint16_t tone_id = atoi(tone_id_str);

	int vol = 26;
	if (arg.argc >= 2)
	{
		char *c_vol = arg.argv[1];
		vol = atoi(c_vol);
	}
	printf("cmd_playtone id: %d, vol: %d\n", tone_id, vol);

	user_set_player_vol( vol );

	user_soundplayer_play( tone_id );

	return CMD_STATUS_OK;
}

static const struct cmd_data player_type_cmds[] = {
		//{"test", cmd_player_test},
		//{"create", cmd_create},
		//{"ctrl", cmd_ctrl},
		//{"destroy", cmd_destroy},
		{"playtone", cmd_playtone},
		//{"stoptone", cmd_stoptone},
		//{"playurl", cmd_playurl},
};

enum cmd_status cmd_listen_player_exec(char *cmd)
{
	return cmd_exec(cmd, player_type_cmds, cmd_nitems(player_type_cmds));
}

static const struct cmd_data g_listen_cmds[] = {
		{"upload_record", cmd_listen_upload_record_exec},
		{"player", cmd_listen_player_exec},
};

enum cmd_status cmd_listen_exec(char *cmd)
{
	return cmd_exec(cmd, g_listen_cmds, cmd_nitems(g_listen_cmds));
}














