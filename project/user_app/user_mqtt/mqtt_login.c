/*
 * mqtt_login.c
 *
 *  Created on: 2022年12月15日
 *      Author: Administrator
 */
#include "user_mqtt.h"


#define LOGIN_TOPIC 	"thing/service/login/token"
char SubLoginTopic[] = "sys/213350486/7089f5a00000/thing/service/login/token" ;

#define PubLoginTopic	"thing/service/login/token_reply"

char subscribe_login_topic(void)
{
	memcpy( &SubLoginTopic[4],gataway_product_id(),9);
	memcpy( &SubLoginTopic[14],gateway_mac_address(),12);

	//if( user_mqtt_subscribe(topic)==0 )
	if( user_mqtt_subscribe(SubLoginTopic)==0 )
	{
		printf("subscribe topic:%s\n",SubLoginTopic);
		return 0;
	}
	return -1;
}

char is_login_topic_msg(char *topic, uint16_t topicLen)
{
	if( SearchSubStr( (uint8_t*)topic,topicLen,(uint8_t*) LOGIN_TOPIC,strlen(LOGIN_TOPIC) ) )
	{
		return TRUE ;
	}
	return FALSE;
}

char login_msg_parse(char *msg,uint16_t msgLen)
{
	cJSON *msg_root = NULL;
	//cJSON *params_json=NULL;
	//cJSON *user_info = NULL;
	//cJSON *token_json = NULL;
	//cJSON *nickname = NULL;
	msg_root= cJSON_Parse(msg);
	if( msg_root == NULL )
	{
		return -1;
	}
	cJSON *data_json = cJSON_GetObjectItem(msg_root,"data");
	if( data_json!=NULL )
	{
		cJSON *info_json = cJSON_GetObjectItem(data_json,"userInfo");
		if( info_json!=NULL )
		{
			cJSON *usrId_json = cJSON_GetObjectItem(info_json,"actualUserId");
			set_actual_userId( usrId_json->valuestring );
			//printf("actualUserId -> %s\n",get_actual_userId());
		}
	}


	cJSON *time_json = cJSON_GetObjectItem(msg_root,"time");
	if( time_json!=NULL )
	{
		user_set_timestamp( time_json->valuedouble );
	}

	clear_request_login_info();
	cJSON_Delete(msg_root);
	return 0;
}

char login_msg_process( MessageData* data )
{
	if( is_login_topic_msg( data->topicName->lenstring.data, data->topicName->lenstring.len)==TRUE )
	{
		login_msg_parse( (char *)data->message->payload,data->message->payloadlen );

		return TRUE;
	}
	return FALSE;
}

char publish_login_msg(uint8_t *info)
{
	if( *(info+3)==PUB_LOGIN_MSG )
	{
		if( *(info+6)==1 )
		{
			if( (*(info+0)>1)&&( GetPackTimeSpace(info)<30 ) )
			{
				return 1;
			}

			*(info+0) += 1;//*(info+0) = 0;//
			SetPackTime( info );

			uint8_t buf[40]={0};
			cJSON *response_root = NULL;
			cJSON *data = NULL;

			response_root = cJSON_CreateObject();

			create_random_string(buf,32);
			cJSON_AddStringToObject( response_root,"id",buf );
			cJSON_AddNumberToObject(response_root,"time",0);

			data = cJSON_CreateObject();
			cJSON_AddStringToObject( data,"productId",(char*)gataway_product_id() );
			cJSON_AddStringToObject( data,"deviceId",(char*)gateway_mac_address() );

			cJSON_AddItemToObject( response_root,"data",data );

			char *response= cJSON_PrintUnformatted(response_root);
			if( user_mqtt_publishs( PubLoginTopic,response )==0 )
			{
				printf("PubLoginTopic: %s\n",response);
			}
			//cJSON_free(response);
			free(response);
			cJSON_Delete(response_root);
		}
		return 1;
	}
	return 0;
}


void request_login_info(void)
{
	uint8_t item[16]={0};
	item[0] = 1;
	item[3] = PUB_LOGIN_MSG;
	item[6] = 1;
	InsertData(SendToServerDatas,item);
}

void clear_request_login_info(void)
{
	clear_data_item( SendToServerDatas,PUB_LOGIN_MSG,0,1);
}

//uint16_t guiLoadingTime = 0;
void loading_time_process(void)
{
	//if( get_timetick_span(guiLoadingTime)>60000 )
	//{
	//	request_login_info();
	//	guiLoadingTime = get_user_timetick();
	//}
}
