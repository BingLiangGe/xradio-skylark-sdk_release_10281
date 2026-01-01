/*
 * mqtt_event_delete.c
 *
 *  Created on: 2023年2月16日
 *      Author: Administrator
 */
#include "user_mqtt.h"

#define EVENT_DELECT_TOPIC 	"thing/event/topology/delete"
#define PubEventDeleteTopic	"thing/event/topology/delete"

char SubEventDeleteTopic[] = "sys/213350486/7089f5a00000/thing/event/topology/delete_reply" ;

char subscribe_event_delete_topic(void)
{
	memcpy( &SubEventDeleteTopic[4],gataway_product_id(),9);
	memcpy( &SubEventDeleteTopic[14],gateway_mac_address(),12);

	if( user_mqtt_subscribe( SubEventDeleteTopic )==0 )
	{
		printf("sub->%s\n",SubEventDeleteTopic);
		return 0;
	}
	return -1;
}

char is_event_delete_topic_msg(char *topic, uint16_t topicLen)
{
	if( SearchSubStr( (uint8_t*)topic,topicLen,(uint8_t*) EVENT_DELECT_TOPIC,strlen(EVENT_DELECT_TOPIC) ) )
	{
		return TRUE ;
	}
	return FALSE;
}
char event_delete_msg_parse(char *msg,uint16_t msgLen)
{
	cJSON *msg_root = NULL;
	if( msg_root == NULL )
	{
		return -1;
	}

	cJSON *data_json = cJSON_GetObjectItem(msg_root,"data");
	if( data_json!=NULL )
	{
		cJSON *pId_json = cJSON_GetObjectItem(data_json,"productId");
		cJSON *dId_json = cJSON_GetObjectItem(data_json,"deviceId");

		if( (pId_json!=NULL)&&(dId_json!=NULL) )
		{
			clear_event_publish_delete_result( dId_json->valuestring );
		}
	}

	cJSON_Delete(msg_root);

	return 0;
}

char event_delete_msg_process( MessageData* data )
{
	if( is_event_delete_topic_msg( data->topicName->lenstring.data, data->topicName->lenstring.len)==TRUE )
	{
		event_delete_msg_parse( (char *)data->message->payload,data->message->payloadlen );
		return TRUE;
	}
	return FALSE;
}

char publish_event_delete_msg(uint8_t *info)
{
	if( *(info+3)==PUB_EVENT_DELETE_MSG )
	{
		if( (*(info+0)>1)&&( GetPackTimeSpace(info)<50 ) )
		{
			return 1;
		}
		*(info+0) += 1;
		SetPackTime( info );
		if( *(info+0)>3 )
		{
			*(info+0) = 0;
		}
		char buf[34] = {0};
		u16 addr = 0;
		cJSON *response_root = cJSON_CreateObject();

		create_random_string( buf, 32);
		cJSON_AddStringToObject( response_root,"id",buf );

		cJSON_AddNumberToObject(response_root,"code",0);

		cJSON *data = cJSON_CreateObject();
		get_product_string(*(info+7), buf);
		cJSON_AddStringToObject( data,"productId",buf );
		addr = *(info+4);
		addr <<= 8;
		addr |= *(info+5);
		get_element_didStr( addr,buf );
		cJSON_AddStringToObject( data,"deviceId",buf );
		cJSON_AddItemToObject( response_root,"data",data );

		cJSON_AddStringToObject( response_root,"msg","success" );

		char *response= cJSON_PrintUnformatted(response_root);
		if( user_mqtt_publishs( PubEventDeleteTopic,response )==0 )
		{
			*(info+0) = 0;
			#if( DEBUG_ENABLE )
			printf("PubeventDeleteTopic: %s\n",response);
			#endif
		}
		//cJSON_free(response);
		free(response);
		cJSON_Delete(response_root);

		return 1;
	}
	return 0;
}



void publish_event_delete_result( uint16_t addr)
{
	u8 item[16] = {0};

	item[0] = 1;
	item[3] = PUB_EVENT_DELETE_MSG;
	////pid///////////////////////
	get_node_info_byAddr(addr, &item[4] );
	item[6] = 1;
	////did///////////////////////////////
	InsertData(SendToServerDatas,item);
}

void clear_event_publish_delete_result( char *strDid )
{
	uint8_t Did[8] = {0},hexLen=0;
	uint16_t id;
	AsciiStr2HexStr( (u8*)strDid,strlen(strDid), Did,&hexLen );
	id = get_element_addr(Did,1);
	clear_data_item( SendToServerDatas,PUB_LINE_MSG,id,1);
}

