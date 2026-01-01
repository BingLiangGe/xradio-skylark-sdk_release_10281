/*
 * mqtt_exist.c
 *
 *  Created on: 2023年2月8日
 *      Author: Administrator
 */
#include "user_mqtt.h"

#define NO_EXIST_TOPIC		"thing/service/device/no_exist"
#define PubNoexistTopic		"thing/service/device/no_exist_reply"

char SubNoexistTopic[] = "sys/213350486/7089f5a00000/thing/service/device/no_exist" ;

uint8_t gucGwBindStatus = 1;

uint8_t GetGwBindStatus(void)
{
	return gucGwBindStatus ;
}

char subscribe_no_exist_topic(void)
{
	memcpy( &SubNoexistTopic[4],gataway_product_id(),9);
	memcpy( &SubNoexistTopic[14],gateway_mac_address(),12);
	if( user_mqtt_subscribe( SubNoexistTopic )==0 )
	{
		printf("subscribe topic:%s\n",SubNoexistTopic);
		return 0;
	}
	return -1;
}

char is_no_exist_topic_msg(char *topic, uint16_t topicLen)
{
	if( SearchSubStr( (uint8_t*)topic,topicLen,(uint8_t*) NO_EXIST_TOPIC,strlen(NO_EXIST_TOPIC) ) )
	{
		return TRUE ;
	}
	return FALSE;
}

char no_exist_msg_parse(char *msg,uint16_t msgLen)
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
		cJSON *proId_json = cJSON_GetObjectItem(data_json,"productId");
		if( proId_json!=NULL )
		{
			if( get_product_type( proId_json->valuestring )==0 )
			{
				gucGwBindStatus = 0;
				if( get_node_cnt() )
				{
					delete_all_node();
					delete_union_data();
					write_end_addr( 20 );
				}
			}else
			{
				cJSON *did_json = cJSON_GetObjectItem(data_json,"deviceId");
				if( did_json!=NULL )
				{
					u8 did[16]={0},hexlen;
					AsciiStr2HexStr( (u8*)did_json->valuestring,strlen(did_json->valuestring), did,&hexlen);
					mesh_delete_node_byStrDid( did_json->valuestring);
					delete_element_by_devid( did );
				}
			}
		}
	}
	cJSON *time_json = cJSON_GetObjectItem(msg_root,"time");
	if( time_json!=NULL )
	{
		user_set_timestamp( time_json->valuedouble );
	}
	cJSON_Delete(msg_root);
	return 0;
}

char no_exist_msg_process( MessageData* data )
{
	if( is_no_exist_topic_msg( data->topicName->lenstring.data, data->topicName->lenstring.len)==TRUE )
	{
		no_exist_msg_parse( (char *)data->message->payload,data->message->payloadlen );
		return TRUE;
	}
	return FALSE;
}

