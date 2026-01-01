/*
 * sys_info.c
 *
 *  Created on: 2023年3月10日
 *      Author: Administrator
 */
#include "includes.h"
#include "../../include/net/aiui/inc/aiui_audio_control.h"

//#define __use_new_board__

#ifdef __use_new_board__
#define  chg_vol_setp       5
#define  chg_vol_low       12//10
#define  chg_vol_max       25//22//

uint32_t  g_SoundValue = chg_vol_max;//22;//25;//default:25

static uint32_t volTab[10]={12,13,15,17,18,19,20,21,22,24};
//static uint32_t volTab[10]={12,12,14,15,16,17,18,19,20,21};
//static uint32_t volTab[10]={10,11,12,13,14,15,16,17,18,19};
#else
#define  chg_vol_setp       5
#define  chg_vol_low       12//10
#define  chg_vol_max       22

uint32_t  g_SoundValue = chg_vol_max;
static uint32_t volTab[10]={12,12,14,15,16,17,18,19,20,21};
//static uint32_t volTab[10]={10,11,12,13,14,15,16,17,18,19};

#endif

enum
{
	vol_percen_01,
	vol_percen_10,
    vol_percen_20,
    vol_percen_30,
    vol_percen_40,
    vol_percen_50,
    vol_percen_60,
    vol_percen_70,
    vol_percen_80,
    vol_percen_90,    
};



uint8_t get_SoundValue(void)
{
	return g_SoundValue ;
}

void set_SoundValue(uint32_t param)
{
	g_SoundValue = param;
	set_player_sound();
	printf("system vol set:%d\n",g_SoundValue);
}

void set_sound_param(uint8_t param)
{
	g_SoundValue = param;
}
void set_SoundPercentage_NoAck(uint8_t param)
{
	if(param >= 100)
	{
		if(get_SoundValue() >= chg_vol_max)
		{
			user_soundplayer_play( TONE_ID_42 );
		}
		set_SoundValue(chg_vol_max);
		return;
	}else
	{
		if(param >= 90)
			set_SoundValue(volTab[vol_percen_90]);
		else if(param >= 80)
	        set_SoundValue(volTab[vol_percen_80]);
		else if(param >= 70)
	        set_SoundValue(volTab[vol_percen_70]);
		else if(param >= 60)
	        set_SoundValue(volTab[vol_percen_60]);
		else if(param >= 50)
	        set_SoundValue(volTab[vol_percen_50]);
		else if(param >= 40)
	        set_SoundValue(volTab[vol_percen_40]);
		else if(param >= 30)
	        set_SoundValue(volTab[vol_percen_30]);
		else if(param >= 20)
	        set_SoundValue(volTab[vol_percen_20]);
		else if(param >= 10)
	        set_SoundValue(volTab[vol_percen_10]);
		else
			set_SoundValue(volTab[vol_percen_01]);
	}
}
void set_SoundPercentage(uint32_t param)
{

	printf("set_SoundPercentage...=%d\n",param);

	
	if(param >= 100){
		if(get_SoundValue() >= chg_vol_max)
			user_soundplayer_play( TONE_ID_42 );
		else
			user_soundplayer_play( TONE_ID_33 );
		
			set_SoundValue(chg_vol_max);
		return;
	}else{
		user_soundplayer_play( TONE_ID_33 );
		if(param >= 90)
			set_SoundValue(volTab[vol_percen_90]);
		else if(param >= 80)
	        set_SoundValue(volTab[vol_percen_80]);
		else if(param >= 70)
	        set_SoundValue(volTab[vol_percen_70]);
		else if(param >= 60)
	        set_SoundValue(volTab[vol_percen_60]);
		else if(param >= 50)
	        set_SoundValue(volTab[vol_percen_50]);
		else if(param >= 40)
	        set_SoundValue(volTab[vol_percen_40]);
		else if(param >= 30)
	        set_SoundValue(volTab[vol_percen_30]);
		else if(param >= 20)
	        set_SoundValue(volTab[vol_percen_20]);
		else if(param >= 10)
	        set_SoundValue(volTab[vol_percen_10]);		
		else
			set_SoundValue(volTab[vol_percen_01]);

	}

}


void sys_sound_change(SoundType type, uint32_t param)
{
	switch(type)
	{
		case SYS_VOL_UP:
			if(get_SoundValue() >= chg_vol_max)
			{
				//vol max
				user_soundplayer_play( TONE_ID_42 );
				set_SoundValue(chg_vol_max);
			}else{
		        user_soundplayer_play( TONE_ID_33 );
				if((get_SoundValue()+chg_vol_setp) > chg_vol_max)
					set_SoundValue(chg_vol_max);
				else
					set_SoundValue(get_SoundValue()+chg_vol_setp);
			}
			break;

		case SYS_VOL_DN:
			if(get_SoundValue() > chg_vol_low)
					{
						user_soundplayer_play( TONE_ID_33 );
						if((get_SoundValue()-chg_vol_setp) < chg_vol_low)
							set_SoundValue(chg_vol_low);
						else
							set_SoundValue(get_SoundValue()-chg_vol_setp);
					}else{
					//vol min
					user_soundplayer_play( TONE_ID_43 );
					set_SoundValue(chg_vol_low);
					
				}			
			break;

		case SYS_VOL_SET:			
			set_SoundPercentage(param);
			break;

		case SYS_VOL_MIN:
			user_soundplayer_play( TONE_ID_43 );
			set_SoundValue(chg_vol_low);
			break;

		case SYS_VOL_MAX:
			user_soundplayer_play( TONE_ID_42 );
			set_SoundValue(chg_vol_max);
			break;

			default:
				break;
	}
}






