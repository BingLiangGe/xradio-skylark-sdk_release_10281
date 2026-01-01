/*
 * mqtt_line.c
 *
 *  Created on: 2023年1月2日
 *      Author: Administrator
 */
#include "user_mqtt.h"

char LineId[36] = {0};

#define LINE_TOPIC		"thing/event/topology/line_reply"
#define PubLineTopic	"thing/event/topology/line"

char SubLineTopic[] = "sys/213350486/7089f5a00000/thing/event/topology/line_reply" ;

void clear_post_device_online_status(char *strDid);

uint8_t gucHeartbeatResponseFlag = 0;
uint8_t gucGetLineData = 0;
uint8_t gucHeartbeatNoResponseCnt = 0;

u16 hb_rand_num=0;


char subscribe_line_topic(void)
{
    hb_rand_num = (rand()%6000);
	memcpy( &SubLineTopic[4],gataway_product_id(),9);
	memcpy( &SubLineTopic[14],gateway_mac_address(),12);
	if( user_mqtt_subscribe( SubLineTopic )==0 )
	{
		printf("subscribe topic:%s\n",SubLineTopic);
		return 0;
	}
	return -1;
}

char is_line_topic_msg(char *topic, uint16_t topicLen)
{
	if( SearchSubStr( (uint8_t*)topic,topicLen,(uint8_t*) LINE_TOPIC,strlen(LINE_TOPIC) ) )
	{
		return TRUE ;
	}
	return FALSE;
}
char line_msg_parse(char *msg,uint16_t msgLen)
{
	cJSON *msg_root = NULL;
	msg_root= cJSON_Parse(msg);
	if( msg_root == NULL )
	{
		cJSON_Delete(msg_root);
		return -1;
	}
	cJSON *codeJson = cJSON_GetObjectItem(msg_root,"code");
	cJSON *data_json =cJSON_GetObjectItem(msg_root,"data");
	if( data_json!=NULL )
	{
		cJSON *pidJson = cJSON_GetObjectItem(data_json,"productId");
		cJSON *didJson = cJSON_GetObjectItem(data_json,"deviceId");
		if( (pidJson!=NULL)&&(didJson!=NULL) )
		{
			clear_post_device_online_status( didJson->valuestring );
			if( (codeJson!=NULL)&&(codeJson->valueint==150) )
			{
				u8 did[16]={0},hexlen;
				AsciiStr2HexStr( (u8*)didJson->valuestring,strlen(didJson->valuestring), did,&hexlen);
				mesh_delete_node_byStrDid( didJson->valuestring);
				delete_element_by_devid( did );
			}
		}
	}
	cJSON_Delete(msg_root);
	return 0;
}

char line_msg_process( MessageData* data )
{
	if( is_line_topic_msg( data->topicName->lenstring.data, data->topicName->lenstring.len)==TRUE )
	{
		gucHeartbeatResponseFlag = 1;
		gucGetLineData = 1;
		line_msg_parse( (char *)data->message->payload,data->message->payloadlen );
		return TRUE;
	}
	return FALSE;
}

char publish_line_msg(uint8_t *info)
{
	if( *(info+3)==PUB_LINE_MSG )
	{
		if( *(info+6)==1 )
		{
			if( *(info+0)==1 )
			{
				create_random_string( LineId,32 );
				LineId[32] = 0;
			}
			if( (*(info+0)>1)&&( GetPackTimeSpace(info)<50 ) )
			{
				return 1;
			}
			*(info+0) += 1;
			SetPackTime( info );
			if( *(info+0)>25 )
			{
				*(info+0) = 0;
			}
			uint8_t devid[16]={0};
			cJSON *response_root = NULL;
			cJSON *param = NULL;

			response_root = cJSON_CreateObject();
			cJSON_AddStringToObject( response_root,"id",LineId );
			cJSON_AddNumberToObject(response_root,"code",0);
			param = cJSON_CreateObject();

			get_product_string( *(info+7),(char*)devid);
			cJSON_AddStringToObject( param,"productId",(char*)devid );

			HexStr2AsciiStr( (info+10),6,devid );
			cJSON_AddStringToObject( param,"deviceId",(char*)devid );

			if( *(info+8)==1 )
			{
				cJSON_AddBoolToObject( param,"line",true);
			}else
			{
				cJSON_AddBoolToObject( param,"line",false);
			}
			cJSON_AddItemToObject( response_root,"data",param );
			cJSON_AddStringToObject( response_root,"msg","success" );

			char *response= cJSON_PrintUnformatted(response_root);

			if( user_mqtt_publishs( PubLineTopic,response )==0 )
			{
				#if( DEBUG_ENABLE )
				printf("PubLineTopic: %s\n",response);
				#endif
			}
			//cJSON_free(response);
			free(response);
			cJSON_Delete(response_root);
			//cJSON_Delete(param);
		}else if( *(info+6)==0xFF )
		{
			if( user_mqtt_publishs( PubLineTopic,"HB" )==0 )
			{
				*(info+0) = 0;
				printf("PubLineTopic: HB\n");
			}
		}
		//post_next_devices_online();
		return 1;
	}
	return 0;
}
uint8_t gucPostLineSn = 0;
uint8_t post_device_online_status(u16 elementAddr,u8 productType,u8 onlineStatus)
{
	//byte 0:次数，0和ff无效
	//byte 1-2:时间，单位是0.1s
	//byte 3:主题类型
	//byte 4-5:id
	//byte 6: 1 online, 2 offline
	//byte 7: productType
	//byte 10-15: did
	uint8_t item[16]={0};

	item[0] = 1;
	item[3] = PUB_LINE_MSG;
	item[4] = (u8)(elementAddr>>8);
	item[5] = (u8)(elementAddr>>0);
	//item[6] = onlineStatus;
	item[6] = 1;
	item[7] = productType;
	item[8] = onlineStatus;
	item[9] = gucPostLineSn++;
	get_element_device_id(elementAddr,&item[10] );
	return InsertData(SendToServerDatas,item);
}


void post_heartbeat(void)
{
	uint8_t item[16]={0};
	item[0] = 1;
	item[3] = PUB_LINE_MSG;
	item[4] = 0;
	item[5] = 0;
	item[6] = 0xFF;
	item[7] = 0;
	InsertData(SendToServerDatas,item);
}

void clear_post_device_online_status(char *strDid)
{
	uint8_t Did[8] = {0},hexLen=0;
	uint16_t id;
	AsciiStr2HexStr( (u8*)strDid,strlen(strDid), Did,&hexLen );
	id = get_element_addr(Did,1);
	clear_data_item( SendToServerDatas,PUB_LINE_MSG,id,1);
}
u16 postHeartbeatTime = 0;


void post_heartbeat_process(void)
{
	if( get_timetick_span(postHeartbeatTime)>(3000+hb_rand_num) )
	//if( get_timetick_span(postHeartbeatTime)>250 )
	{
		post_heartbeat();
		postHeartbeatTime = get_user_timetick();
		hb_rand_num = (rand()%6000);
		if(gucHeartbeatResponseFlag)
			gucHeartbeatNoResponseCnt++;
		else
			gucHeartbeatNoResponseCnt=0;
		gucHeartbeatResponseFlag = 0;
	}else if( !gucHeartbeatResponseFlag && get_timetick_span(postHeartbeatTime)>500 )
	{
		//if( gucGetLineData )
		if(gucHeartbeatNoResponseCnt>=5)
		{
			user_mqtt_disconnect();
			//gucGetLineData = 0;
			gucHeartbeatNoResponseCnt=0;
		}
		gucHeartbeatResponseFlag = 1;
	}
}



