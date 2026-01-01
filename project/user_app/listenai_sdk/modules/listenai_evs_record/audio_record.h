/*
 * audio_record.h
 *
 *  Created on: 2023年2月27日
 *      Author: Administrator
 */

#ifndef PROJECT_USER_APP_LISTENAI_SDK_MODULES_LISTENAI_EVS_RECORD_AUDIO_RECORD_H_
#define PROJECT_USER_APP_LISTENAI_SDK_MODULES_LISTENAI_EVS_RECORD_AUDIO_RECORD_H_


#include "includes.h"

// @描  述:	录音通道掩码枚举
// @说
// 明：录音机支持从8个不同声道中获取数据，主要包括：麦克风1、麦克风2、参考信号1、参考信号2、降噪数据1、降噪数据2、测试数据、降噪数据3
// 		（对于只有单声道参考信号的情况，参考信号2将是参考信号1的拷贝）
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

void listen_record_start(void);
void listen_record_stop(void);
void user_record_init(void);



#endif /* PROJECT_USER_APP_LISTENAI_SDK_MODULES_LISTENAI_EVS_RECORD_AUDIO_RECORD_H_ */
