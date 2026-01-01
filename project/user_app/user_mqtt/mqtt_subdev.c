/*
 * mqtt_subdev.c
 *
 *  Created on: 2023年7月17日
 *      Author: Administrator
 */

#include "user_mqtt.h"


#define SUBDEV_TOPIC 	    "thing/service/topology/subdevice"
#define PubSubDevTopic	    "thing/service/topology/subdevice_reply"

char SubbSubDevTopic[] = "sys/213350486/7089f5a00000/thing/service/topology/subdevice_reply" ;

char subscribe_subdev_topic(void)
{
	memcpy( &SubbSubDevTopic[4],gataway_product_id(),9);
	memcpy( &SubbSubDevTopic[14],gateway_mac_address(),12);

	if( user_mqtt_subscribe( SubbSubDevTopic )==0 )
	{
		printf("subscribe topic:%s\n",SubbSubDevTopic);
		return 0;
	}
	return -1;
}

char is_subdev_topic_msg(char *topic, uint16_t topicLen)
{
	if( SearchSubStr( (uint8_t*)topic,topicLen,(uint8_t*) PubSubDevTopic,strlen(PubSubDevTopic) ) )
	{
		return TRUE ;
	}
	return FALSE;
}


void request_toServerData(char *str,uint8_t len)
{
	uint8_t item[16]={0};
	item[0] = 1;
	item[3] = PUB_SUBDEV_MSG;
	item[4] = 0;
	item[5] = 0;
	item[6] = 1;
	item[7] = 0;

	InsertData(SendToServerDatas,item);
}


char subdev_msg_parse(char *msg,uint16_t msgLen)
{
	requst_server_subdevice_list(msg,msgLen);
	return 0;
}

char subdev_msg_process( MessageData* data )
{
	if( is_subdev_topic_msg( data->topicName->lenstring.data, data->topicName->lenstring.len)==TRUE )
	{
		subdev_msg_parse( (char *)data->message->payload,data->message->payloadlen );
		return TRUE;
	}
	return FALSE;
}


char publish_subdev_msg(uint8_t *info)
{
	if( *(info+3)==PUB_SUBDEV_MSG )
	{


			if( user_mqtt_publishs( SUBDEV_TOPIC,"list dev data" )==0 )
			{
				#if( DEBUG_ENABLE )
				printf("Subdev Topic: %s\n","list dev data");
				#endif
			}
			*(info+0) = 0;

	}
	return 0;
}


