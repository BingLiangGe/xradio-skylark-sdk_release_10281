/*
 * mqtt_clock.c
 *
 *  Created on: 2023年5月9日
 *      Author: Administrator
 */

#include "user_mqtt.h"

char ClockId[36] = {0};
uint32_t gulClockPid = 0;
uint32_t gClockPlaying=0;
#define CLOCK_TOPIC 	"thing/service/trigger/clock"
//#define PubClockTopic	"thing/service/trigger/clock_reply"
#define PubClockTopic	"thing/service/topology/ota_reply"
#define PubLockTopic	"thing/service/device/lock_reply"
#define PubPlayerTopic	"thing/service/device/player_reply"

char SubbClockTopic[] = "sys/213350486/7089f5a00000/thing/service/trigger/clock" ;


uint8_t  reply_lock_status=0;


char subscribe_clock_topic(void)
{
	memcpy( &SubbClockTopic[4],gataway_product_id(),9);
	memcpy( &SubbClockTopic[14],gateway_mac_address(),12);

	if( user_mqtt_subscribe( SubbClockTopic )==0 )
	{
		printf("subscribe topic:%s\n",SubbClockTopic);
		return 0;
	}
	return -1;
}

char is_clock_topic_msg(char *topic, uint16_t topicLen)
{
	if( SearchSubStr( (uint8_t*)topic,topicLen,(uint8_t*) CLOCK_TOPIC,strlen(CLOCK_TOPIC) ) )
	{
		return TRUE ;
	}
	return FALSE;
}

//status:0:unlock  1:lock
void replay_gateway_lock_status(uint8_t status)
{
#if (LOCK_GATEWAY == 0)
	return;
#endif
	uint8_t item[16]={0};
	if(status == 6)
	{
		gucLockGateway = 0 ;
		if( write_key( "GWLK",&gucLockGateway,1 )==0 )
		{
			write_key( "GWLK",&gucLockGateway,1 );
		}	
                return;
	}
	if(status == 7)
	{
		gucLockGateway = 1 ;
		if( write_key( "GWLK",&gucLockGateway,1 )==0 )
		{
			write_key( "GWLK",&gucLockGateway,1 );
		}	
                return;
	}	
	item[0] = 1;
	item[3] = PUB_CLOCK_MSG;
	item[4] = 0;
	item[5] = 0;
	item[6] = 0xff;
	item[7] = 0;
	reply_lock_status = status;
	InsertData(SendToServerDatas,item);
}


//status: player end
void replay_gateway_player_stop(void)
{

	uint8_t item[16]={0};

	item[0] = 1;
	item[3] = PUB_CLOCK_MSG;
	item[4] = 0;
	item[5] = 0;
	item[6] = 0x66;
	item[7] = 0;

	InsertData(SendToServerDatas,item);
}


char clock_msg_parse(char *msg,uint16_t msgLen)
{
	cJSON *msg_root = NULL;
	msg_root= cJSON_Parse(msg);
	if( msg_root == NULL )
	{
		cJSON_Delete(msg_root);
		return -1;
	}
#if defined(LOCK_GATEWAY)

	cJSON *en_json = cJSON_GetObjectItem(msg_root,"enable");
	if( en_json!=NULL )
	{
		uint8_t enable = 0;
		enable = en_json->valueint;
		if( enable!=gucLockGateway )
		{
			gucLockGateway = enable ;
			if( write_key( "GWLK",&gucLockGateway,1 )==0 )
			{
				write_key( "GWLK",&gucLockGateway,1 );
			}
			if( gucLockGateway )
			{
				relay_control( POWERSTATE_1,0 );
				relay_control( POWERSTATE_2,0 );
			}
		}
                replay_gateway_lock_status(enable);
	}
#endif
	cJSON *time_json = cJSON_GetObjectItem(msg_root,"time");
	if( time_json!=NULL )
	{
		if( gClockPlaying == 1 )
		{
			gClockPlaying=0;
			user_soundplayer_stop();
			OS_MSleep(100);
		}		
		user_soundplayer_play( TONE_ID_68 );
		gClockPlaying = 1;
	}
	cJSON_Delete(msg_root);
	return 0;
}

char clock_msg_process( MessageData* data )
{
	if( is_clock_topic_msg( data->topicName->lenstring.data, data->topicName->lenstring.len)==TRUE )
	{
		clock_msg_parse( (char *)data->message->payload,data->message->payloadlen );
		return TRUE;
	}
	return FALSE;
}



char publish_clock_msg(uint8_t *info)
{
	if( *(info+3)==PUB_CLOCK_MSG )
	{
		if( *(info+6)==1 )//查询逛逛是否被锁的状态
		{
			cJSON *response_root = NULL;

			response_root = cJSON_CreateObject();
			cJSON_AddNumberToObject( response_root,"code",2 );
			cJSON_AddStringToObject( response_root,"deviceId",gateway_mac_address() );
			cJSON_AddStringToObject( response_root,"action","query" );

			char *response= cJSON_PrintUnformatted(response_root);
			if( user_mqtt_publishs( PubClockTopic,response )==0 )
			{
				#if( DEBUG_ENABLE )
				printf("PubClockTopic: %s\n",response);
				#endif
			}
			free(response);
			cJSON_Delete(response_root);
			*(info+0) = 0;
		}
		else if( *(info+6)==0xff )
		{
			cJSON *response_lock_root = NULL;

			response_lock_root = cJSON_CreateObject();

			cJSON_AddNumberToObject( response_lock_root,"enable",reply_lock_status );

			char *resp= cJSON_PrintUnformatted(response_lock_root);
			if( user_mqtt_publishs( PubLockTopic,resp )==0 )
			{
				#if( DEBUG_ENABLE )
				printf("PubLockTopic: %s\n",resp);
				#endif
			}
			free(resp);
			cJSON_Delete(response_lock_root);
			*(info+0) = 0;		
		}
		else if( *(info+6)==0x66 )
		{
			cJSON *response_player_root = NULL;

			response_player_root = cJSON_CreateObject();

			cJSON_AddNumberToObject( response_player_root,"playerStop",0 );

			char *resp1= cJSON_PrintUnformatted(response_player_root);
			if( user_mqtt_publishs( PubPlayerTopic,resp1 )==0 )
			{
		#if( DEBUG_ENABLE )
				printf("PubPlayerTopic: %s\n",resp1);
		#endif
			}
			free(resp1);
			cJSON_Delete(response_player_root);
			*(info+0) = 0;		
		}
		else
		{
			 *(info+0) = 0;
		}
		return 1;
	}
	return 0;
}

void request_gateway_lock_status(void)
{
	uint8_t item[16]={0};
	item[0] = 1;
	item[3] = PUB_CLOCK_MSG;
	item[4] = 0;
	item[5] = 0;
	item[6] = 1;
	item[7] = 0;
	InsertData(SendToServerDatas,item);
}



