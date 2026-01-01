/*
 * mqtt_unbind.c
 *
 *  Created on: 2022年12月15日
 *      Author: Administrator
 */

#include "user_mqtt.h"

#define UNBIND_TOPIC 	"thing/service/topology/mesh/unbind"

char SubUnbindTopic[] = "sys/213350486/7089f5a00000/thing/service/topology/mesh/unbind" ;

char subscribe_unbind_topic(void)
{
	memcpy( &SubUnbindTopic[4],gataway_product_id(),9);
	memcpy( &SubUnbindTopic[14],gateway_mac_address(),12);

	if( user_mqtt_subscribe(SubUnbindTopic)==0 )
	{
		printf("subscribe topic:%s\n",SubUnbindTopic);
		return 0;
	}
	return -1;
}

char is_unbind_topic_msg(char *topic, uint16_t topicLen)
{
	if( SearchSubStr( (uint8_t*)topic,topicLen,(uint8_t*) UNBIND_TOPIC,strlen(UNBIND_TOPIC) ) )
	{
		return TRUE ;
	}
	return FALSE;
}
char unbind_msg_parse(char *msg,uint16_t msgLen)
{
	/*cJSON *msg_root = NULL;
	cJSON *params_json = NULL;
	cJSON *id = NULL;
	cJSON *productId = NULL;
	cJSON *deviceId = NULL;
	msg_root= cJSON_Parse(msg);
	if( msg_root == NULL )
	{
		return -1;
	}
	params_json = cJSON_GetObjectItem(msg_root,"params");

	id = cJSON_GetObjectItem(msg_root,"id");
	productId = cJSON_GetObjectItem(params_json,"productId");
	deviceId = cJSON_GetObjectItem(params_json,"deviceId");

	printf("id:%s,productId:%s,deviceId:%s\n",id->valuestring,productId->valuestring,deviceId->valuestring);*/

	return 0;
}

char unbind_msg_process( MessageData* data )
{
	if( is_unbind_topic_msg( data->topicName->lenstring.data, data->topicName->lenstring.len)==TRUE )
	{
		unbind_msg_parse( (char *)data->message->payload,data->message->payloadlen );
		return TRUE;
	}
	return FALSE;
}




