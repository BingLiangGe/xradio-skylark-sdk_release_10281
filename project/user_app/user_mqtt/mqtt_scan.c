/*
 * mqtt_scan.c
 *
 *  Created on: 2023年3月24日
 *      Author: Administrator
 */

#include "user_mqtt.h"

#define SCAN_TOPIC 	"thing/service/device/scan"
char SubScanTopic[] = "sys/213350486/7089f5a00000/thing/service/device/scan" ;

char subscribe_scan_topic(void)
{
	memcpy( &SubScanTopic[4],gataway_product_id(),9);
	memcpy( &SubScanTopic[14],gateway_mac_address(),12);

	if( user_mqtt_subscribe( SubScanTopic )==0 )
	{
		printf("sub->%s\n",SubScanTopic);
		return 0;
	}
	return -1;
}

char is_scan_topic_msg(char *topic, uint16_t topicLen)
{
	if( SearchSubStr( (uint8_t*)topic,topicLen,(uint8_t*) SCAN_TOPIC,strlen(SCAN_TOPIC) ) )
	{
		return TRUE ;
	}
	return FALSE;
}

/////////////////////////////////////////////////////////////////////////////////////

char scan_msg_parse(char *msg,uint16_t msgLen)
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
		if( pid!=NULL )
		{
			gulAddPid = GetAsciiValue(pid->valuestring);
			if( (gulAddPid==9337719)||(gulAddPid==9337720) )//9337719大门锁,9337720房间锁
			{
				start_provision_rfLock();
			}else
			{
				start_provision_device(pid->valuestring );
			}
		}
	}

	cJSON_Delete(msg_root);
	return 0;
}

char scan_msg_process( MessageData* data )
{
	if( is_scan_topic_msg( data->topicName->lenstring.data, data->topicName->lenstring.len)==TRUE )
	{
		scan_msg_parse( (char *)data->message->payload,data->message->payloadlen );
		return TRUE;
	}
	return FALSE;
}








