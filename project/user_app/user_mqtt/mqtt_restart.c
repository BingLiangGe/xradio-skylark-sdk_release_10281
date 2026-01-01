/*
 * mqtt_restart.c
 *
 *  Created on: 2023年2月16日
 *      Author: Administrator
 */
#include "user_mqtt.h"

#define RESTART_TOPIC 	"thing/service/device/restart"

char SubRestartTopic[] = "sys/213350486/7089f5a00000/thing/service/device/restart" ;


char subscribe_restart_topic(void)
{
	memcpy( &SubRestartTopic[4],gataway_product_id(),9);
	memcpy( &SubRestartTopic[14],gateway_mac_address(),12);

	if( user_mqtt_subscribe( SubRestartTopic )==0 )
	{
		printf("sub->%s\n",SubRestartTopic);
		return 0;
	}
	return -1;
}


char is_restart_topic_msg(char *topic, uint16_t topicLen)
{
	if( SearchSubStr( (uint8_t*)topic,topicLen,(uint8_t*) RESTART_TOPIC,strlen(RESTART_TOPIC) ) )
	{
		return TRUE ;
	}
	return FALSE;
}

char restart_msg_parse(char *msg,uint16_t msgLen)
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
		cJSON *pid = cJSON_GetObjectItem(data_json,"productId");
		if( SearchSubStr( (uint8_t*)pid->valuestring,strlen(pid->valuestring), (uint8_t*)gataway_product_id(),strlen(gataway_product_id())) )
		{
			HAL_WDG_Reboot();
		}
	}

	cJSON_Delete(msg_root);
	return 0;
}

char restart_msg_process( MessageData* data )
{
	if( is_restart_topic_msg( data->topicName->lenstring.data, data->topicName->lenstring.len)==TRUE )
	{
		restart_msg_parse( (char *)data->message->payload,data->message->payloadlen );
		return TRUE;
	}
	return FALSE;
}


