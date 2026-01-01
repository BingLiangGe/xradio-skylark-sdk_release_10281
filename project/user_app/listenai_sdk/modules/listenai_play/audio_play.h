/*
 * audio_play.h
 *
 *  Created on: 2023年2月1日
 *      Author: Administrator
 */

#ifndef PROJECT_USER_APP_LISTENAI_SDK_MODULES_LISTENAI_PLAY_AUDIO_PLAY_H_
#define PROJECT_USER_APP_LISTENAI_SDK_MODULES_LISTENAI_PLAY_AUDIO_PLAY_H_

#include "includes.h"
void audio_play_init(void);
void user_soundplayer_play( uint16_t tone_id );
void aiui_toneplayer_play(const char *url);

void user_soundplayer_stop( void );
void paly_response_wakeup(void);

uint8_t get_play_status(void);

void user_set_player_vol( uint8_t vol );

#endif /* PROJECT_USER_APP_LISTENAI_SDK_MODULES_LISTENAI_PLAY_AUDIO_PLAY_H_ */
