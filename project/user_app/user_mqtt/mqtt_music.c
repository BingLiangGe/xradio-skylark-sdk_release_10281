/*
 * mqtt_music.c
 *
 *  Created on: 2023年3月25日
 *      Author: Administrator
 */
#include "user_mqtt.h"
#
#include "./../../../../../include/net/aiui/inc/aiui_audio_control.h"
#include "./../../../../../include/net/aiui/inc/aiui_media_parse.h"


#define MUSIC_TOPIC 	"thing/service/music/change"
#define PubMusicTopic	"thing/service/music/change_reply"
char SubMusicTopic[] = "sys/213350486/7089f5a00000/thing/service/music/change" ;


char subscribe_music_topic(void)
{
	memcpy( &SubMusicTopic[4],gataway_product_id(),9);
	memcpy( &SubMusicTopic[14],gateway_mac_address(),12);

	if( user_mqtt_subscribe( SubMusicTopic )==0 )
	{
		printf("sub->%s\n",SubMusicTopic);
		return 0;
	}
	return -1;
}


char is_music_topic_msg(char *topic, uint16_t topicLen)
{
	if( SearchSubStr( (uint8_t*)topic,topicLen,(uint8_t*) MUSIC_TOPIC,strlen(MUSIC_TOPIC) ) )
	{
		return TRUE ;
	}
	return FALSE;
}

extern const char *aiui_convert_url(const char *itemID, const int rate);
extern void aiui_media_free();
extern void aiui_save_music_list( char *mId );
extern void set_SoundPercentage(uint32_t param);
extern void set_SoundPercentage_NoAck(uint8_t param);
extern void set_list_pos(char *mId);
char music_msg_parse(char *msg,uint16_t msgLen)
{
	cJSON *msg_root = NULL;
	msg_root= cJSON_Parse(msg);
	if( msg_root == NULL )
	{
		return -1;
	}
	cJSON *data_json = cJSON_GetObjectItem(msg_root,"data");
	if( data_json!=NULL )
	{
		cJSON *type_json = cJSON_GetObjectItem(data_json,"type");
		if( type_json!=NULL )
		{
			uint8_t typeNum = 0;
			if(type_json->type==cJSON_Number)
			{
				typeNum = (uint8_t)(type_json->valueint);
			}else
			{
				typeNum = GetAsciiValue( type_json->valuestring );
			}
			cJSON *musicId_json = cJSON_GetObjectItem(data_json,"musicId");
			if( typeNum==0 )
			{

				if( musicId_json!=NULL )
				{
					set_list_pos( musicId_json->valuestring );
					char *url = (char *)aiui_convert_url( musicId_json->valuestring,1 );
					aiui_toneplayer_play( url );
					printf("music id %s, url %s\n", musicId_json->valuestring, url);

				}
			}else if( typeNum==1 )
			{
				aiui_audio_ctrl_cmd(AIUI_AUDIO_CTRL_STOP,NULL);
			}else if( typeNum==2 )
			{
				set_list_pos( musicId_json->valuestring );
				char *url = (char *)aiui_convert_url( musicId_json->valuestring,1 );
				aiui_toneplayer_play( url );
			}else if( typeNum==3 )
			{
				cJSON *voljson = cJSON_GetObjectItem(data_json,"volume");
				uint8_t vol  = GetAsciiValue( voljson->valuestring );

				set_SoundPercentage_NoAck( vol );
			}
			printf("music type:%s...\n",type_json->valuestring);
		}

		cJSON *list_json = cJSON_GetObjectItem(data_json,"MusicMenuList");
		if( list_json!=NULL )
		{
			int array_size =cJSON_GetArraySize(list_json);
			if( array_size )
			{
				aiui_media_free();
			}
			cJSON *arrItem =NULL;
			cJSON  *musicId ,*playStatus;
			for( uint8_t i=0;i<array_size;i++ )
			{
				arrItem = cJSON_GetArrayItem(list_json,i);
				musicId = cJSON_GetObjectItem(arrItem,"musicId");

				playStatus = cJSON_GetObjectItem(arrItem,"status");
				aiui_save_music_list( musicId->valuestring );
				if( playStatus->valueint == 2 )
				{
					char *url = (char *)aiui_convert_url( musicId->valuestring,1 );
					aiui_toneplayer_play( url );
					set_list_pos( musicId->valuestring );
				}
			}
			if( array_size )upload_music_list();

		}
	}

	cJSON_Delete(msg_root);
	return 0;
}

char music_msg_process( MessageData* data )
{
	if( is_music_topic_msg( data->topicName->lenstring.data, data->topicName->lenstring.len)==TRUE )
	{
		music_msg_parse( (char *)data->message->payload,data->message->payloadlen );
		return TRUE;
	}
	return FALSE;
}

char publish_music_msg(uint8_t *info)
{
	if( *(info+3)==PUB_MUSIC_MSG )
	{
		if( *(info+6)==1 )//musi list
		{
			if( (*(info+0)>1)&&( GetPackTimeSpace(info)<50 ) )
			{
				return 1;
			}
			*(info+0) += 1;
			SetPackTime( info );
			if( *(info+0)>3 )
			{
				*(info+0) = 0;
			}
			char buf[36] = {0};

			cJSON *response_root = cJSON_CreateObject();

			create_random_string( buf,32);
			cJSON_AddStringToObject( response_root,"id",buf );

			cJSON *data = cJSON_CreateObject();

			cJSON *arrItem = cJSON_CreateArray();
			aiui_playlist_t *playlist = aiui_get_media_info();
			for(uint8_t z=0; z<playlist->item_num; z++ )
			{
				cJSON *item = cJSON_CreateObject();
				cJSON_AddNumberToObject(item,"status",1);
				cJSON_AddStringToObject( item,"musicId",playlist->item[z].itemID);
				cJSON_AddItemToArray( arrItem,item);
			}
			cJSON_AddItemToObject( data,"MusicMenuList",arrItem );
			cJSON_AddItemToObject( response_root,"data",data );

			char *response= cJSON_PrintUnformatted(response_root);
			if( user_mqtt_publishs( PubMusicTopic,response )==0 )
			{
				printf("PubMusicTopic: %s\n",response);
				*(info+0) = 0;
			}
			free(response);
			cJSON_Delete(response_root);
			//cJSON_Delete(data);
		}
		return 1;
	}
	return 0;
}

void upload_music_list(void)
{
	uint8_t item[16]={0};
	item[0] = 1;
	item[3] = PUB_MUSIC_MSG;
	item[6] = 1;
	InsertData(SendToServerDatas,item);
}

























