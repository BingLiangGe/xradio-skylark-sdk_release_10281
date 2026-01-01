/*
 * mqtt_reset.c
 *
 *  Created on: 2023年5月2日
 *      Author: Administrator
 */
#include "user_mqtt.h"

char SubResetTopic[] = "sys/213350486/7089f5a00000/thing/service/device/reset" ;

#define RESET_TOPIC	"thing/service/device/reset"

char subscribe_reset_topic(void)
{
	memcpy( &SubResetTopic[4],gataway_product_id(),9);
	memcpy( &SubResetTopic[14],gateway_mac_address(),12);

	if( user_mqtt_subscribe( SubResetTopic )==0 )
	{
		printf("subscribe topic:%s\n",SubResetTopic);
		return 0;
	}
	return -1;
}

char is_reset_topic_msg(char *topic, uint16_t topicLen)
{
	if( SearchSubStr( (uint8_t*)topic,topicLen,(uint8_t*) RESET_TOPIC,strlen(RESET_TOPIC) ) )
	{
		return TRUE ;
	}
	return FALSE;
}

extern void reset_mesh_device(void);
char reset_msg_process( MessageData* data )
{
	if( is_reset_topic_msg( data->topicName->lenstring.data, data->topicName->lenstring.len)==TRUE )
	{
		printf("reset mesh......\n");
		reset_mesh_device();
		return TRUE;
	}
	return FALSE;
}


