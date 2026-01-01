/*
 * mqtt_delect.c
 *
 *  Created on: 2022年12月15日
 *      Author: Administrator
 */
#include "user_mqtt.h"


#define DELECT_TOPIC 	"thing/service/topology/delete"
#define PubDeleteTopic	"thing/service/topology/delete_reply"

char DeleteId[36] = {0};

char SubDeleteTopic[] = "sys/213350486/7089f5a00000/thing/service/topology/delete" ;

uint8_t gucDeleteGw = 0;
uint16_t guiDeleteGwTime = 0;
char subscribe_delete_topic(void)
{
	memcpy( &SubDeleteTopic[4],gataway_product_id(),9);
	memcpy( &SubDeleteTopic[14],gateway_mac_address(),12);

	if( user_mqtt_subscribe( SubDeleteTopic )==0 )
	{
		printf("subscribe topic:%s\n",SubDeleteTopic);
		return 0;
	}
	return -1;
}

char is_delete_topic_msg(char *topic, uint16_t topicLen)
{
	if( SearchSubStr( (uint8_t*)topic,topicLen,(uint8_t*) DELECT_TOPIC,strlen(DELECT_TOPIC) ) )
	{
		return TRUE ;
	}
	return FALSE;
}

char delete_msg_parse(char *msg,uint16_t msgLen)
{
	cJSON *msg_root = NULL;
	cJSON *params_json = NULL;
	cJSON *id = NULL;
	cJSON *productId = NULL;
	cJSON *deviceId = NULL;
	msg_root= cJSON_Parse(msg);
	if( msg_root == NULL )
	{
		return -1;
	}
	params_json = cJSON_GetObjectItem(msg_root,"data");

	id = cJSON_GetObjectItem(msg_root,"id");
	if( id!=NULL )
	{
		memcpy( DeleteId,id->valuestring,strlen(id->valuestring) );
	}
	productId = cJSON_GetObjectItem(params_json,"productId");
	deviceId = cJSON_GetObjectItem(params_json,"deviceId");

	if( (deviceId!=NULL)&&(productId!=NULL) )
	{
		u32 pid = 0;
		u8 did[16]={0},hexlen;
		pid = GetAsciiValue( productId->valuestring );
		AsciiStr2HexStr( (u8*)deviceId->valuestring,strlen(deviceId->valuestring), did,&hexlen);
		if( strcmp( deviceId->valuestring,gateway_mac_address() )==0 )
		{
			delete_all_node();
			delete_union_data();
			sync_control_init();
			gucDeleteGw = 0xab;
			guiDeleteGwTime = get_user_timetick();
			delete_wifi_info();
			user_config_wifi();
			write_end_addr( 20 );
			OS_MSleep(1000);
			user_soundplayer_play( TONE_ID_8 );

		}else
		{
			mesh_delete_node_byStrDid( deviceId->valuestring);
			delete_element_by_devid( did );
		}
		publish_delete_result(1,pid,did );
		start_requst_list(1);
	}

	cJSON_Delete(msg_root);

	return 0;
}



char delete_msg_process( MessageData* data )
{

	if( is_delete_topic_msg( data->topicName->lenstring.data, data->topicName->lenstring.len)==TRUE )
	{
		delete_msg_parse( (char *)data->message->payload,data->message->payloadlen );
		return TRUE;
	}
	return FALSE;
}

/*
{
    "id": "123", //消息ID
    "code": 0, //0:成功  -1:失败
    "data": {
        "productId": "56789", //产品ID
        "deviceId": "123456" //设备ID
    },
    "msg": "success", //消息描述
}
*/
char publish_delete_msg(uint8_t *info)
{
	if( *(info+3)==PUB_DELETE_MSG )
	{
		if( *(info+6)==1 )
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

			cJSON *response_root = NULL;
			cJSON *data = NULL;

			response_root = cJSON_CreateObject();
			cJSON_AddStringToObject( response_root,"id",DeleteId );
			cJSON_AddNumberToObject(response_root,"code",0);
			data = cJSON_CreateObject();

			get_product_string(*(info+7), (char*)buf);
			cJSON_AddStringToObject( data,"productId",(char*)buf );

			HexStr2AsciiStr( (info+10),6,buf );
			cJSON_AddStringToObject( data,"deviceId",(char*)buf );

			cJSON_AddItemToObject( response_root,"data",data );

			cJSON_AddStringToObject( response_root,"msg","success" );

			char *response= cJSON_PrintUnformatted(response_root);

			if( user_mqtt_publishs( PubDeleteTopic,response )==0 )
			{
				*(info+0) = 0;
				#if( DEBUG_ENABLE )
				printf("PubDeleteTopic: %s\n",response);
				#endif
			}
			//cJSON_free(response);
			free(response);
			cJSON_Delete(response_root);
			//cJSON_Delete(data);
		}
	}

	return 0;
}

void publish_delete_result(char result,u32 pid, u8 *did)
{
	u8 item[16] = {0};
	u16 addr;
	item[0] = 1;
	item[3] = PUB_DELETE_MSG;
	addr = get_element_addr(did,1);
	item[4] = (u8)(addr>>8);
	item[5] = (u8)(addr>>0);
	item[6] = result;
	////pid///////////////////////
	item[7] = get_product_type_u32( pid );
	////did///////////////////////////////
	item[10] = *(did+0);
	item[11] = *(did+1);
	item[12] = *(did+2);
	item[13] = *(did+3);
	item[14] = *(did+4);
	item[15] = *(did+5);

	InsertData(SendToServerDatas,item);
}

void clear_publish_delete_result( u8 *did )
{
	/*uint8_t Did[8] = {0},hexLen=0;
	uint16_t id;
	AsciiStr2HexStr( (u8*)strDid,strlen(strDid), Did,&hexLen );
	id = get_element_addr(Did,1);
	clear_data_item( SendToServerDatas,PUB_LINE_MSG,id,1);
	*/
}
uint8_t gucResetMeshFlag = 0;
void reset_mesh_device(void)
{
	delete_all_node();
	delete_union_data();
	sync_control_init();
	gucDeleteGw = 0xab;
	gucResetMeshFlag = 1;
	guiDeleteGwTime = get_user_timetick();
}
void reset_mesh_process(void)
{
	if( gucDeleteGw && get_timetick_span(guiDeleteGwTime)>150 )
	{
		if( gucDeleteGw==0xab )
		{
			if( have_data_item( MeshSendBuf )==0 )
			{
				OS_MSleep(800);
				send_clear_mesh_node();
				OS_MSleep(200);

				gucDeleteGw = 0;
				if( gucResetMeshFlag )
				{
					send_gateway_reset();
					gucResetMeshFlag = 0;
				}
			}else if( get_timetick_span(guiDeleteGwTime)>3000 )
			{
				send_clear_mesh_node();
				gucDeleteGw = 0;
				if( gucResetMeshFlag )
				{
					//OS_MSleep(50);
					//send_clear_mesh_node();
					OS_MSleep(100);
					send_gateway_reset();
					gucResetMeshFlag = 0;
				}
			}
		}
	}
}










