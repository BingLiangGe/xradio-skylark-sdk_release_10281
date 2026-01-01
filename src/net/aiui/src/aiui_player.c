#include <string.h>
#include <stdio.h>
#include "aiui_log.h"
#include "aiui_wrappers_os.h"
#define AIUI_SUPPORT_PLAY_URL

#ifndef AIUI_SUPPORT_PLAY_URL
#    include "aiui_list.h"
#    include "aiui_url_download.h"
#    include "aiui_mp3_decode.h"
#endif

#include "aiui_player.h"

#define AIUI_TAG "aiui_player"

extern void aiui_toneplayer_play();
extern void user_soundplayer_stop( void );
AIUI_PLAYER_HANDLE aiui_media_init()
{
    return NULL;
}

void aiui_media_uninit(AIUI_PLAYER_HANDLE handle) {}

void aiui_media_play(AIUI_PLAYER_HANDLE handle, const char *url)
{
    //printf("play tts url = %s %p", url, handle);
	do{
	aiui_toneplayer_play(url);
	}while(0);
}

void aiui_media_stop(AIUI_PLAYER_HANDLE handle, const char *url)
{
	user_soundplayer_stop();
}

void aiui_media_resume(AIUI_PLAYER_HANDLE handle, const char *url) {}

int aiui_media_get_volume(AIUI_PLAYER_HANDLE handle)
{
    return 50;
}

void aiui_media_volume_change(AIUI_PLAYER_HANDLE handle, int vol) {}
