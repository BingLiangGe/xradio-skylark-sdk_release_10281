/*
 * mqtt_bind_succ.c
 *
 *  Created on: 2023年7月4日
 *      Author: Administrator
 */

#include "user_mqtt.h"


#define BINDSUCC_TOPIC 	    "thing/event/topology/bind_success"
#define PubBindSuccTopic	"thing/event/topology/bind_success_reply"

char SubbBindSuccTopic[] = "sys/213350486/7089f5a00000/thing/event/topology/bind_success_reply" ;

char subscribe_bindsucc_topic(void)
{
	memcpy( &SubbBindSuccTopic[4],gataway_product_id(),9);
	memcpy( &SubbBindSuccTopic[14],gateway_mac_address(),12);

	if( user_mqtt_subscribe( SubbBindSuccTopic )==0 )
	{
		printf("subscribe topic:%s\n",SubbBindSuccTopic);
		return 0;
	}
	return -1;
}

char is_bindsucc_topic_msg(char *topic, uint16_t topicLen)
{
	if( SearchSubStr( (uint8_t*)topic,topicLen,(uint8_t*) PubBindSuccTopic,strlen(PubBindSuccTopic) ) )
	{
		return TRUE ;
	}
	return FALSE;
}

static void request_bindsucc_post(void)
{
	uint8_t item[16]={0};
	item[0] = 1;
	item[3] = PUB_BINDSUCC_MSG;
	item[4] = 0;
	item[5] = 0;
	item[6] = 1;
	item[7] = 0;
	InsertData(SendToServerDatas,item);
}


char bindsucc_msg_parse(char *msg,uint16_t msgLen)
{
	request_bindsucc_post();
	return 0;
}

char bindsucc_msg_process( MessageData* data )
{
	if( is_bindsucc_topic_msg( data->topicName->lenstring.data, data->topicName->lenstring.len)==TRUE )
	{
		bindsucc_msg_parse( (char *)data->message->payload,data->message->payloadlen );
		return TRUE;
	}
	return FALSE;
}


char publish_bindsucc_msg(uint8_t *info)
{
	if( *(info+3)==PUB_BINDSUCC_MSG )
	{

			cJSON *response_root = NULL;

			response_root = cJSON_CreateObject();

			cJSON_AddStringToObject( response_root,"hardwareversion",GATEWAY_HW_VERSION);
			cJSON_AddStringToObject( response_root,"softwareversion",GATEWAY_SW_VERSION);
			char *response= cJSON_PrintUnformatted(response_root);
			if( user_mqtt_publishs( BINDSUCC_TOPIC,response )==0 )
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


