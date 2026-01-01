/*
 * mqtt_hash.c
 *
 *  Created on: 2022年12月28日
 *      Author: Administrator
 */
#include "user_mqtt.h"

extern uint32_t gulAddPid;

char HashId[36] = {0};

#define HASH_TOPIC		"thing/event/device/hash_reply"
//#define PubHashTopic	"thing/event/device/hash"
#define PubHashTopic	"thing/service/device/hash"

char SubHashTopic[] = "sys/213350486/7089f5a00000/thing/event/device/hash_reply" ;

void clear_request_device_info(void);

char subscribe_hash_topic(void)
{
	memcpy( &SubHashTopic[4],gataway_product_id(),9);
	memcpy( &SubHashTopic[14],gateway_mac_address(),12);
	if( user_mqtt_subscribe( SubHashTopic )==0 )
	{
		printf("subscribe topic:%s\n",SubHashTopic);
		return 0;
	}
	return -1;
}

char is_hash_topic_msg(char *topic, uint16_t topicLen)
{
	if( SearchSubStr( (uint8_t*)topic,topicLen,(uint8_t*) HASH_TOPIC,strlen(HASH_TOPIC) ) )
	{
		return TRUE ;
	}
	return FALSE;
}
/*
*{"code":0,"data":"32861b2bf44959c0345242cd3c5ea058","id":"123","msg":"success"}
*/
char hash_msg_parse(char *msg,uint16_t msgLen)
{
	cJSON *msg_root = NULL;
	cJSON *data_json = NULL;
	cJSON *code_json = NULL;
	u8 code = 0;
	//cJSON *deviceId = NULL;
	msg_root= cJSON_Parse(msg);
	if( msg_root == NULL )
	{
		cJSON_Delete(msg_root);
		return -1;
	}
	clear_request_device_info();
	code_json = cJSON_GetObjectItem(msg_root,"code");
	if( code_json!=NULL )
	{
		code = (u8)(code_json->valueint);
	}
	data_json = cJSON_GetObjectItem(msg_root,"data");


	if( data_json!=NULL )
	{
		get_network_sha_data( code,NULL,data_json->valuestring );
		printf("hash data:%s\n",data_json->valuestring);
	}

	cJSON_Delete(msg_root);
	return 0;
}

char hash_msg_process( MessageData* data )
{
	if( is_hash_topic_msg( data->topicName->lenstring.data, data->topicName->lenstring.len)==TRUE )
	{
		hash_msg_parse( (char *)data->message->payload,data->message->payloadlen );
		return TRUE;
	}
	return FALSE;
}


/*
{
    "id": "123",
    "code": 0,
    "params": {
            "deviceId": "1207d08e7280"
        }
    ,
    "msg": "success"
}
 */
char publish_hash_msg(uint8_t *info)
{
	if( *(info+3)==PUB_HASH_MSG )
	{
		if( *(info+6)==1 )
		{
			if( *(info+0)==1 )
			{
				create_random_string( HashId,32 );
				HashId[32] = 0;
			}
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
			uint8_t devid[16]={0};
			uint8_t buf[16]={0};
			cJSON *response_root = NULL;
			cJSON *data = NULL;

			response_root = cJSON_CreateObject();

			create_random_string(HashId,32);
			cJSON_AddStringToObject( response_root,"id",HashId );
			//cJSON_AddNumberToObject(response_root,"time",0);

			data = cJSON_CreateObject();

			NumberToStr(gulAddPid,buf);
			cJSON_AddStringToObject( data,"productId",(char*)buf );

			HexStr2AsciiStr( (info+7),6,devid );
			cJSON_AddStringToObject( data,"deviceId",(char*)devid );

			cJSON_AddItemToObject( response_root,"data",data );
			cJSON_AddStringToObject( response_root,"msg","success" );

			char *response= cJSON_PrintUnformatted(response_root);

			if( user_mqtt_publishs( PubHashTopic,response )==0 )
			{
				*(info+0) = 0 ;
				#if( DEBUG_ENABLE )
				printf("PubHashTopic: %s\n",response);
				#endif
			}
			//cJSON_free(response);
			free(response);
			cJSON_Delete(response_root);
		}
		return 1;
	}
	return 0;
}

void request_device_info(uint8_t nodeIdx, uint8_t *mac)
{
	uint8_t item[16]={0};
	item[0] = 1;
	item[3] = PUB_HASH_MSG;
	item[5] = nodeIdx ;
	item[6] = 1;
	item[7] = *(mac+5);
	item[8] = *(mac+4);
	item[9] = *(mac+3);
	item[10] = *(mac+2);
	item[11] = *(mac+1);
	item[12] = *(mac+0);
	InsertData(SendToServerDatas,item);
}
void request_device_info1(uint8_t nodeIdx, uint8_t *mac)
{
	uint8_t item[16]={0};
	item[0] = 1;
	item[3] = PUB_HASH_MSG;
	item[5] = nodeIdx ;
	item[6] = 1;
	memcpy( &item[7],mac,6);
	InsertData(SendToServerDatas,item);
}
void clear_request_device_info(void)
{
	clear_data_item( SendToServerDatas,PUB_HASH_MSG,0,1);
}










