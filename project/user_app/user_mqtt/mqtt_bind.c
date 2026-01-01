/*
 * mqtt_bind.c
 *
 *  Created on: 2023年1月30日
 *      Author: Administrator
 */

#include "user_mqtt.h"

#define BIND_TOPIC		"thing/service/device/bind"
#define PubBindTopic	"thing/service/device/bind_reply"

uint8_t bindId[20] = {0};
uint16_t BindList[8] = {0};

char SubBindTopic[] = "sys/213350486/7089f5a00000/thing/service/device/bind" ;

void publish_bind_result(void);

char subscribe_bind_topic(void)
{
	memcpy( &SubBindTopic[4],gataway_product_id(),9);
	memcpy( &SubBindTopic[14],gateway_mac_address(),12);
	if( user_mqtt_subscribe( SubBindTopic )==0 )
	{
		printf("subscribe topic:%s\n",SubBindTopic);
		return 0;
	}
	return -1;
}

char is_bind_topic_msg(char *topic, uint16_t topicLen)
{
	if( SearchSubStr( (uint8_t*)topic,topicLen,(uint8_t*) BIND_TOPIC,strlen(BIND_TOPIC) ) )
	{
		return TRUE ;
	}
	return FALSE;
}
/*
多联多控绑定下发
/thing/service/device/bind
{
	"id": "123", //消息ID
	"time": 1524448722000, //时间
	"data":
	{
		"groupId": "12133", //多联多控组ID
		"deviceList":[{ //扩展参数(不一定都有)
			"physicalDeviceId":"xx",//主设备ID
			"identifier":"powerstate_1"//属性key
		}]
	}
}
*/
char bind_msg_parse(char *msg,uint16_t msgLen)
{
	cJSON *msg_root = NULL;

	msg_root= cJSON_Parse(msg);
	if( msg_root == NULL )
	{
		cJSON_Delete(msg_root);
		return -1;
	}
	cJSON *id_json = cJSON_GetObjectItem(msg_root,"id");
	cJSON *data_json = cJSON_GetObjectItem(msg_root,"data");
	if( data_json!=NULL )
	{
		cJSON *list_json = cJSON_GetObjectItem(data_json,"deviceList");
		cJSON *item = NULL;
		cJSON *DeviceId = NULL;
		cJSON *identifier = NULL;
		uint8_t iden = 0;
		uint8_t list[16] = {0xb3};
		char groudIdStr[16]={0};
		uint16_t nodeAddr = 0,i;

		cJSON *groupId = cJSON_GetObjectItem(data_json,"groupId");
		if( groupId!=NULL )
		{
			memcpy( groudIdStr,groupId->valuestring,15);
			memset(bindId,0,20);
			memcpy( bindId,groupId->valuestring,strlen(groupId->valuestring) );
		}
		int array_size =cJSON_GetArraySize(list_json);

		for( i=0;i<8;i++ )BindList[i] = 0;
		for( i=0;i<array_size;i++ )
		{
			nodeAddr = 0;
			item = cJSON_GetArrayItem(list_json,i) ;
			DeviceId = cJSON_GetObjectItem(item,"physicalDeviceId");
			identifier = cJSON_GetObjectItem(item,"identifier");
			if( strcmp( identifier->valuestring,"powerstate" )==0 )
			{
				iden = 1;
			}else if( strcmp( identifier->valuestring,"powerstate_1" )==0 )
			{
				iden = 1;
			}else if( strcmp( identifier->valuestring,"powerstate_2" )==0 )
			{
				iden = 2;
			}else if( strcmp( identifier->valuestring,"powerstate_3" )==0 )
			{
				iden = 3;
			}
			if( strcmp( DeviceId->valuestring,gateway_mac_address() )==0 )
			{
				nodeAddr = iden ;
			}else
			{
				nodeAddr = get_element_addr_byDidStr( DeviceId->valuestring );
				if( iden )
				{
					nodeAddr += (iden-1);
				}
			}
			if(nodeAddr==0)break;
			BindList[i] = nodeAddr;
			list[(i*2)+1] = (uint8_t)(nodeAddr>>8);
			list[(i*2)+2] = (uint8_t)(nodeAddr>>0);
		}

		if( array_size>1 )//save
		{
			write_key( groudIdStr,list,(array_size*2+1) );
			sync_control_init();
			printf("save bind %s\n",groudIdStr);
		}else
		{
			del_key( groudIdStr );
			sync_control_init();
			printf("delete bind %s\n",groudIdStr);
		}
	}

	cJSON_Delete(msg_root);
	publish_bind_result();

	return 0;
}
char bind_msg_process( MessageData* data )
{
	if( is_bind_topic_msg( data->topicName->lenstring.data, data->topicName->lenstring.len)==TRUE )
	{
		bind_msg_parse( (char *)data->message->payload,data->message->payloadlen );
		return TRUE;
	}
	return FALSE;
}

char publish_bind_msg(uint8_t *info)
{
	if( *(info+3)==PUB_BIND_MSG )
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
			uint8_t buf[40]={0},j;

			cJSON *response_root = cJSON_CreateObject();

			create_random_string(buf,32);
			cJSON_AddStringToObject( response_root,"id",buf );
			cJSON_AddNumberToObject(response_root,"code",0);

			cJSON *data_json = cJSON_CreateObject();
			cJSON_AddStringToObject( data_json,"groupId",bindId );

			cJSON *list_json = cJSON_CreateArray();
			for( j=0;j<8;j++ )
			{
				if( BindList[j] )
				{
					cJSON *item_json = cJSON_CreateObject();
					if( BindList[j]<4 ) //addr
					{
						if( BindList[j]==1 )
						{
							cJSON_AddStringToObject( item_json,"identifier","powerstate_1" );
						}else if( BindList[j]==2 )
						{
							cJSON_AddStringToObject( item_json,"identifier","powerstate_2" );
						}else if( BindList[j]==3 )
						{
							cJSON_AddStringToObject( item_json,"identifier","powerstate_3" );
						}
						cJSON_AddStringToObject( item_json,"physicalDeviceId",gateway_mac_address() );
					}else
					{
						u8 tyep =  get_pId_byAddr( BindList[j] );
						if( (tyep<4)||(tyep==DANHUO_SW2_TYPE)||(tyep==DANHUO_SW3_TYPE) )
						{
							u16 baddr =  get_element_base_addr( BindList[j] );
							u8 nodeidx  = (BindList[j]-baddr) ;

							if( nodeidx==0 )
							{
								cJSON_AddStringToObject( item_json,"identifier","powerstate_1" );
							}else if( nodeidx==1 )
							{
								cJSON_AddStringToObject( item_json,"identifier","powerstate_2" );
							}else if( nodeidx==2 )
							{
								cJSON_AddStringToObject( item_json,"identifier","powerstate_3" );
							}
						}else
						{
							cJSON_AddStringToObject( item_json,"identifier","powerstate" );
						}
						memset(buf,0,32);
						get_element_didStr( BindList[j],(char *)buf );
						cJSON_AddStringToObject( item_json,"physicalDeviceId",buf  );
					}
					cJSON_AddItemToArray( list_json,item_json );
				}else
				{
					break;
				}
			}
			cJSON_AddItemToObject( data_json,"deviceList",list_json);
			cJSON_AddItemToObject( response_root,"data",data_json);
			cJSON_AddStringToObject( response_root,"msg","success");

			char *response= cJSON_PrintUnformatted(response_root);
			if( user_mqtt_publishs( PubBindTopic,response )==0 )
			{
				*(info+0) = 0;
				#if( DEBUG_ENABLE )
				printf("PubBindTopic: %s\n",response);
				#endif
			}
			free(response);
			//cJSON_free(response);
			cJSON_Delete(response_root);
		}
	}

	return 0;
}

void publish_bind_result(void)
{
	static bindsn = 1;
	u8 item[16] = {0};
	item[0] = 1;
	item[3] = PUB_BIND_MSG;
	item[6] = 1;
	item[8]  = bindsn++;
	InsertData(SendToServerDatas,item);
}




