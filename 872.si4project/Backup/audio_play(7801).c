/*
 * audio_play.c
 *
 *  Created on: 2023年2月1日
 *      Author: Administrator
 */
#include "audio_play.h"
#include <stdio.h>
#include "common/apps/player_app.h"
#include "kernel/os/os_time.h"
#include "evs_tone.h"
#include "./../../../../../include/net/aiui/inc/aiui_audio_control.h"
#include "listenai_uart.h"
enum 
{
	PLAY_TYPE_LOC,
	PLAY_TYPE_URL,
};


static player_base *player;
uint8_t isCompleted = 0;
uint8_t audioInitFlag = 0;
uint8_t play_type = 0;
extern uint32_t gClockPlaying;

extern void aiui_audio_stop(void);
extern int Is_aiuiMultiTalk(void);
extern void Set_aiuiMultiTalk(int param);
extern int aiui_iscontinue_play(void);
extern void aiui_setcontinue_playtag(int flag);

extern int  Get_LastGuardStatus(void);
extern void Set_LastGuardStatus(int param);

extern void print_heap(void);
static void player_demo_callback(player_events event, void *data, void *arg)
{
    switch (event) {
    case PLAYER_EVENTS_MEDIA_PREPARED:
        //printf("media is prepared. play media now.\n");
        //printf("you can use player to seek, get duration(by size), get current position(by tell) from now on.\n");
        break;
    case PLAYER_EVENTS_MEDIA_STOPPED:
        //printf("media is stopped by user.\n");
        isCompleted = 1;
        gucFlashOprateFlag = 0;
        if(gClockPlaying)
        {
			user_soundplayer_play( TONE_ID_68 );
			break;
        }
        break;
    case PLAYER_EVENTS_MEDIA_ERROR:
        //printf("error occur\n");
    	gucFlashOprateFlag = 0;
        isCompleted = 1;
        if(gClockPlaying)
        {
			user_soundplayer_play( TONE_ID_68 );
			break;
        }
		if(play_type == PLAY_TYPE_URL)
		{
		    if(aiui_iscontinue_play())
				aiui_audio_ctrl_cmd(AIUI_AUDIO_CTRL_PLAY_END,NULL);
			else
				aiui_setcontinue_playtag(0);
		}

        break;
    case PLAYER_EVENTS_MEDIA_PLAYBACK_COMPLETE:
    	gucFlashOprateFlag = 0;
        //printf("media play is completed\n");
        isCompleted = 1;
		//if((Is_aiuiMultiTalk() == 1)&&(play_type == PLAY_TYPE_URL))
		//{		    
		//	aiui_set_wakeup(true);
		//	return;
		//}
        if(gClockPlaying)
        {
			user_soundplayer_play( TONE_ID_68 );
			break;
        }
		if(play_type == PLAY_TYPE_URL)
		{
			gucGetOutlineCmd = 0;
			if(aiui_iscontinue_play())
				aiui_audio_ctrl_cmd(AIUI_AUDIO_CTRL_PLAY_END,NULL);
			else
				aiui_setcontinue_playtag(0);
		}
        break;
    default:
        break;
    }

    if( isCompleted )
    {
    	print_heap();
    }
}


void set_player_sound(void)
{
	uint8_t delaycnt = 20,vol ;

	player->setvol(player, get_SoundValue());

	while( delaycnt-- )
	{
		if( isCompleted )break;
		OS_MSleep(100);
	}
	vol = get_SoundValue() ;
	write_key( "VOL",&vol,1 );
}

void audio_play_init(void)
{
	uint8_t vol=0,len=0;
	player =  player_create();
	if( player==NULL)
	{
		return ;
	}
	player->set_callback(player, player_demo_callback, NULL);

	if( read_key( "VOL", &vol,&len ) )
	{
		set_sound_param(vol);
	}
#if( GATEWAY_TYPE==2 )
	player->setvol(player, 25);
#else
	player->setvol(player, get_SoundValue());
#endif
}

uint8_t get_play_status(void)
{
	return isCompleted;
}


void aiui_toneplayer_play(const char *url)
{
	int ret =0;
	
	if(Get_LastGuardStatus()&&(!gucGetOutlineCmd))
	 {
		  Set_LastGuardStatus(0);
		  user_soundplayer_play(TONE_ID_51);
		  gucGetOutlineCmd = 0;
		  return;
	 }

	if( gucGetOutlineCmd )
	{
		return ;
	}

#if 0//multi talk need close 
	do{
		OS_MSleep(20);
		//printf("wait play url sound.......\n");
	}while(get_play_status() == 0);
#endif

	if( audioInitFlag==0 )
	{
		audio_play_init();
		audioInitFlag = 1;
	}
	if( isCompleted==0 )
	{
		player->stop(player);
		OS_MSleep(50);
	}

	isCompleted = 0;
    play_type = PLAY_TYPE_URL;
    print_heap();
	ret = player->play(player, url);
	if (ret != 0)
	{
		printf("music play fail.\n");
	}	
}


void user_soundplayer_play( uint16_t tone_id )
{
	int ret ;    
	
	if( audioInitFlag==0 )
	{
		audio_play_init();
		audioInitFlag = 1;
	}
	uint8_t delay = 20 ;
	while( gucFlashOprateFlag )
	{
		OS_MSleep(100);
		delay--;
		if( delay==0 )break;
	}
	gucFlashOprateFlag = 1;

	if( isCompleted==0 )
	{
		player->stop(player);
		OS_MSleep(200);
	}
	isCompleted = 0;
    play_type = PLAY_TYPE_LOC;


	ret = player->play(player, get_tone_url(tone_id));
	
	if (ret != 0)
	{
		printf("music play fail.\n");
	}
}

void user_soundplayer_stop( void )
{
	player->stop(player);
}
void paly_response_wakeup(void)
{
	uint8_t ran ;
	ran = rand()%4;
	switch(ran)
	{
#if 1
		case 0:user_soundplayer_play( TONE_ID_1 );break;
		//case 1:user_soundplayer_play( TONE_ID_2 );break;
		case 1:user_soundplayer_play( TONE_ID_3 );break;
		case 2:user_soundplayer_play( TONE_ID_3 );break;
		case 3:user_soundplayer_play( TONE_ID_4 );break;
#else
		case 0:user_soundplayer_play( TONE_ID_2 );break;
		//case 1:user_soundplayer_play( TONE_ID_2 );break;
		case 1:user_soundplayer_play( TONE_ID_2 );break;
		case 2:user_soundplayer_play( TONE_ID_2 );break;
		case 3:user_soundplayer_play( TONE_ID_2 );break;

#endif
		default:break;
	}
}

void user_set_player_vol( uint8_t vol )
{
	player->setvol(player, vol );
}


/*
void audio_play_test(void)
{

	uint8_t ran ;
	ran = rand()%4;
	switch(ran)
	{
		case 0:user_soundplayer_play( TONE_ID_1 );break;
		case 1:user_soundplayer_play( TONE_ID_2 );break;
		case 2:user_soundplayer_play( TONE_ID_3 );break;
		case 3:user_soundplayer_play( TONE_ID_4 );break;
		default:break;
	}
}*/





