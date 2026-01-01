/*
 * mqtt_code.c
 *
 *  Created on: 2023年6月8日
 *      Author: Administrator
 */

#include "user_mqtt.h"

extern uint8_t gucRequestOffolineIr;

char dev_opt[40] = {0};


#define CODE_TOPIC 	    "thing/event/offline/code"
#define PubCodeTopic	"thing/event/offline/code_reply"

char SubbCodeTopic[] = "sys/213350486/7089f5a00000/thing/event/offline/code" ;
char subscribe_code_topic(void)
{
	memcpy( &SubbCodeTopic[4],gataway_product_id(),9);
	memcpy( &SubbCodeTopic[14],gateway_mac_address(),12);

	if( user_mqtt_subscribe( SubbCodeTopic )==0 )
	{
		printf("subscribe topic:%s\n",SubbCodeTopic);
		return 0;
	}
	return -1;
}

char is_code_topic_msg(char *topic, uint16_t topicLen)
{
	if( SearchSubStr( (uint8_t*)topic,topicLen,(uint8_t*) CODE_TOPIC,strlen(CODE_TOPIC) ) )
	{
		return TRUE ;
	}
	return FALSE;
}



char code_msg_parse(char *msg,uint16_t msgLen)
{

	return 0;
}

char code_msg_process( MessageData* data )
{
	if( is_code_topic_msg( data->topicName->lenstring.data, data->topicName->lenstring.len)==TRUE )
	{
		code_msg_parse( (char *)data->message->payload,data->message->payloadlen );
		return TRUE;
	}
	return FALSE;
}



char publish_code_msg(uint8_t *info)
{
	if( *(info+3)==PUB_CODE_MSG )
	{

			cJSON *response_root = NULL;

			response_root = cJSON_CreateObject();

			cJSON_AddStringToObject( response_root,"masterId",gateway_mac_address() );
            cJSON_AddStringToObject( response_root,"keyWord",dev_opt );
			char *response= cJSON_PrintUnformatted(response_root);
			if( user_mqtt_publishs( CODE_TOPIC,response )==0 )
			{
				#if( DEBUG_ENABLE )
				printf("PubCodeTopic: %s\n",response);
				#endif
			}
			free(response);
			cJSON_Delete(response_root);
			*(info+0) = 0;

	}
	return 0;
}

void request_gateway_code(char *str,uint8_t len)
{
	uint8_t item[16]={0};
	gucRequestOffolineIr = 1;
	item[0] = 1;
	item[3] = PUB_CODE_MSG;
	item[4] = 0;
	item[5] = 0;
	item[6] = 1;
	item[7] = 0;
	memset(dev_opt,0,40);
	memcpy(dev_opt,str,len);
	InsertData(SendToServerDatas,item);
}
