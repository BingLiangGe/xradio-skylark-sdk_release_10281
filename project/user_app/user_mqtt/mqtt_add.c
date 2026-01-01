/*
 * mqtt_add.c
 *
 *  Created on: 2022年12月15日
 *      Author: Administrator
 */

#include "user_mqtt.h"

char AddId[36] = {0};
uint32_t gulAddPid = 0;
#define ADD_TOPIC 	"thing/service/topology/add"
#define PubAddTopic	"thing/service/topology/add_reply"

char SubAddTopic[] = "sys/213350486/7089f5a00000/thing/service/topology/add" ;
char subscribe_add_topic(void)
{
	memcpy( &SubAddTopic[4],gataway_product_id(),9);
	memcpy( &SubAddTopic[14],gateway_mac_address(),12);

	if( user_mqtt_subscribe( SubAddTopic )==0 )
	{
		printf("subscribe topic:%s\n",SubAddTopic);
		return 0;
	}
	return -1;
}

char is_add_topic_msg(char *topic, uint16_t topicLen)
{
	if( SearchSubStr( (uint8_t*)topic,topicLen,(uint8_t*) ADD_TOPIC,strlen(ADD_TOPIC) ) )
	{
		return TRUE ;
	}
	return FALSE;
}

char add_msg_parse(char *msg,uint16_t msgLen)
{
	cJSON *msg_root = NULL;

	msg_root= cJSON_Parse(msg);
	if( msg_root == NULL )
	{
		return -1;
	}

	cJSON *id = cJSON_GetObjectItem(msg_root,"id");
	if( id!=NULL )
	{
		u8 slen;
		slen = strlen(id->valuestring) ;
		memcpy(AddId,id->valuestring,slen );
		AddId[slen]  = 0;
	}
	cJSON *params_json = cJSON_GetObjectItem(msg_root,"data");

	cJSON *productId = cJSON_GetObjectItem(params_json,"productId");
	if( productId!=NULL )
	{
		gulAddPid = GetAsciiValue(productId->valuestring);
	}

	cJSON *did_json = cJSON_GetObjectItem(params_json,"deviceId");
	cJSON *sha_json = cJSON_GetObjectItem(params_json,"sha256");
	if( did_json!=NULL  )
	{
		if( (gulAddPid==9337719)||(gulAddPid==9337720) )//9337719大门锁,9337720房间锁
		{
			u8 dids[8] = {0},didlen;
			AsciiStr2HexStr( did_json->valuestring,strlen(did_json->valuestring), dids,&didlen );
			publish_add_result(1,gulAddPid,dids);

			u8 info[12] = {0};
			info[0] = dids[4];
			info[1] = dids[5];
			info[2] = 1;
			info[3] =  get_product_type( productId->valuestring );
			memcpy( &info[4],dids,6 );
			save_node_info(info);

		}else if(sha_json!=NULL)
		{
			get_network_sha_data( 0, did_json->valuestring,sha_json->valuestring );
		}
	}

	printf("id:%s,productId:%s\n",id->valuestring,productId->valuestring);

	cJSON_Delete(msg_root);
	return 0;
}

char add_msg_process( MessageData* data )
{
	if( is_add_topic_msg( data->topicName->lenstring.data, data->topicName->lenstring.len)==TRUE )
	{
		add_msg_parse( (char *)data->message->payload,data->message->payloadlen );
		return TRUE;
	}
	return FALSE;
}

/*
 * {
    "id": "123", //消息ID
    "code": 0, //0:成功  -1:失败
    "data": {
        "productId": "56789", //产品ID
        "deviceId": "123456" //设备ID
    },
    "msg": "success", //消息描述
}
*/
char publish_add_msg(uint8_t *info)
{
	if( *(info+3)==PUB_ADD_MSG )
	{
		if( *(info+6)==1 )
		{
			if( (*(info+0)>1)&&( GetPackTimeSpace(info)<50 ) )
			{
				return 1;
			}
			*(info+0) += 1;
			SetPackTime( info );
			if( *(info+0)>2 )
			{
				*(info+0) = 0;
			}
			uint8_t buf[16]={0};
			uint32_t pid;
			cJSON *response_root = NULL;
			cJSON *data = NULL;


			response_root = cJSON_CreateObject();
			cJSON_AddStringToObject( response_root,"id",AddId );
			cJSON_AddNumberToObject(response_root,"code",0);
			data = cJSON_CreateObject();

			//pid = ((u32)*(info+7)<<16)|((u32)*(info+8)<<8)|((u32)*(info+9)<<0);
			//NumberToStr(pid,buf);
			NumberToStr(gulAddPid,buf);
			cJSON_AddStringToObject( data,"productId",(char*)buf );

			HexStr2AsciiStr( (info+10),6,buf );
			cJSON_AddStringToObject( data,"deviceId",(char*)buf );

			cJSON_AddItemToObject( response_root,"data",data );

			cJSON_AddStringToObject( response_root,"msg","success" );

			char *response= cJSON_PrintUnformatted(response_root);

			if( user_mqtt_publishs( PubAddTopic,response )==0 )
			{
				*(info+0) = 0;
				printf("PubAddTopic: %s\n",response);
			}
			free(response);
			cJSON_Delete(response_root);
			//cJSON_Delete(data);
		}else if( *(info+6)==2 )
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
			uint8_t buf[16]={0};
			uint32_t pid;
			cJSON *response_root = NULL;
			cJSON *data = NULL;


			response_root = cJSON_CreateObject();
			cJSON_AddStringToObject( response_root,"id",AddId );
			cJSON_AddNumberToObject(response_root,"code",-1);
			data = cJSON_CreateObject();

			pid = ((u32)*(info+7)<<16)|((u32)*(info+8)<<8)|((u32)*(info+9)<<0);
			NumberToStr(pid,buf);
			cJSON_AddStringToObject( data,"productId",(char*)buf );

			HexStr2AsciiStr( (info+10),6,buf );
			cJSON_AddStringToObject( data,"deviceId",(char*)buf );

			cJSON_AddItemToObject( response_root,"data",data );

			cJSON_AddStringToObject( response_root,"msg","fail" );

			char *response= cJSON_PrintUnformatted(response_root);

			if( user_mqtt_publishs( PubAddTopic,response )==0 )
			{
				*(info+0) = 0;
				start_requst_list(1);
				#if( DEBUG_ENABLE )
				printf("PubAddTopic: %s\n",response);
				#endif
			}
			//cJSON_free(response);
			free(response);
			cJSON_Delete(response_root);
			//cJSON_Delete(data);
		}
		return 1;
	}
	return 0;
}

void publish_add_result(char result,u32 pid, u8 *did)
{
	u8 item[16] = {0};
	item[0] = 1;
	item[3] = PUB_ADD_MSG;
	item[6] = result;
	////pid///////////////////////
	item[7] = (u8)(pid>>16);
	item[8] = (u8)(pid>>8);
	item[9] = (u8)(pid>>0);
	////did///////////////////////////////
	memcpy( &item[10],did,6 );
	/*
	item[10] = *(did+5);
	item[11] = *(did+4);
	item[12] = *(did+3);
	item[13] = *(did+2);
	item[14] = *(did+1);
	item[15] = *(did+0);
	 */
	InsertData(SendToServerDatas,item);
}







