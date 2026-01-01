/*
 * mqtt_network.c
 *
 *  Created on: 2023年7月4日
 *      Author: Administrator
 */

#include "user_mqtt.h"

extern uint8_t wifi_ssid;
extern uint8_t wifi_level;
extern char *get_wifi_name(void);


#define NETWORK_TOPIC 	    "thing/event/topology/network"
#define PubNetworkTopic	    "thing/event/topology/network_reply"

char SubbNetworkTopic[] = "sys/213350486/7089f5a00000/thing/event/topology/network_reply" ;

char subscribe_network_topic(void)
{
	memcpy( &SubbNetworkTopic[4],gataway_product_id(),9);
	memcpy( &SubbNetworkTopic[14],gateway_mac_address(),12);

	if( user_mqtt_subscribe( SubbNetworkTopic )==0 )
	{
		printf("subscribe topic:%s\n",SubbNetworkTopic);
		return 0;
	}
	return -1;
}

char is_network_topic_msg(char *topic, uint16_t topicLen)
{
	if( SearchSubStr( (uint8_t*)topic,topicLen,(uint8_t*) PubNetworkTopic,strlen(PubNetworkTopic) ) )
	{
		return TRUE ;
	}
	return FALSE;
}

static void request_network_post(void)
{
	uint8_t item[16]={0};
	item[0] = 1;
	item[3] = PUB_NETWORK_MSG;
	item[4] = 0;
	item[5] = 0;
	item[6] = 1;
	item[7] = 0;
	InsertData(SendToServerDatas,item);
}


char netwrok_msg_parse(char *msg,uint16_t msgLen)
{

	cJSON *msg_root = NULL;

	request_network_post();
	msg_root= cJSON_Parse(msg);
	if( msg_root == NULL )
	{
		cJSON_Delete(msg_root);
		return -1;
	}
	cJSON *en_json = cJSON_GetObjectItem(msg_root,"vol");
	if( en_json!=NULL )
	{
		uint8_t value = 0;
		value = en_json->valueint;

        uint32_t volume=((value*22)/100);

		set_SoundValue(volume);
		user_soundplayer_play( TONE_ID_33 );
	}

	//cJSON *time_json = cJSON_GetObjectItem(msg_root,"WIFI");
	//if( time_json!=NULL )
	//{		
	//}
	
	cJSON_Delete(msg_root);
	return 0;
}

char network_msg_process( MessageData* data )
{
	if( is_network_topic_msg( data->topicName->lenstring.data, data->topicName->lenstring.len)==TRUE )
	{
		netwrok_msg_parse( (char *)data->message->payload,data->message->payloadlen );
		return TRUE;
	}
	return FALSE;
}



char publish_network_msg(uint8_t *info)
{
	if( *(info+3)==PUB_NETWORK_MSG )
	{

			cJSON *response_root = NULL;

			response_root = cJSON_CreateObject();

			cJSON_AddStringToObject( response_root,"wifiId",get_wifi_name() );
			cJSON_AddNumberToObject(response_root,"ssid",wifi_ssid);
			cJSON_AddNumberToObject( response_root,"level",wifi_level );
			cJSON_AddNumberToObject( response_root,"vol",get_SoundValue() );
			char *response= cJSON_PrintUnformatted(response_root);
			if( user_mqtt_publishs( NETWORK_TOPIC,response )==0 )
			{
				#if( DEBUG_ENABLE )
				printf("PubNetworkTopic: %s\n",response);
				#endif
			}
			free(response);
			cJSON_Delete(response_root);
			*(info+0) = 0;

	}
	return 0;
}


