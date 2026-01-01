/*
 * mqtt_update.c
 *
 *  Created on: 2023年4月12日
 *      Author: Administrator
 */

#include "user_mqtt.h"

#define UPDATE_TOPIC 	"thing/service/device/update"
#define UPDATE_TOPIC_LEN	27
char SubUpdateTopic[] = "sys/213350486/7089f5a00000/thing/service/device/update" ;

char subscribe_update_topic(void)
{
	memcpy( &SubUpdateTopic[4],gataway_product_id(),9);
	memcpy( &SubUpdateTopic[14],gateway_mac_address(),12);

	if( user_mqtt_subscribe( SubUpdateTopic )==0 )
	{
		printf("sub:%s\n",SubUpdateTopic);
		return 0;
	}
	return -1;
}

char is_update_topic_msg(char *topic, uint16_t topicLen)
{
	if( SearchSubStr( (uint8_t*)topic,topicLen,(uint8_t*) UPDATE_TOPIC,UPDATE_TOPIC_LEN ) )
	{
		return TRUE ;
	}
	return FALSE;
}

char update_msg_parse(char *msg,uint16_t msgLen)
{
	start_requst_list(1);
	return 0;
}

char update_msg_process( MessageData* data )
{
	if( is_update_topic_msg( data->topicName->lenstring.data, data->topicName->lenstring.len)==TRUE )
	{
		update_msg_parse( (char *)data->message->payload,data->message->payloadlen );
		return TRUE;
	}
	return FALSE;
}



