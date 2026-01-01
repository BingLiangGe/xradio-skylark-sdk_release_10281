/*
 * mqtt_signal_study.c
 *
 *  Created on: 2023年2月3日
 *      Author: Administrator
 */
#include "user_mqtt.h"

#define SIGNAL_STUDY_TOPIC 	"thing/service/signal/study"
#define PubSignalStudyTopic	"thing/service/signal/study_reply"

char SubSignalStudyTopic[] = "sys/213350486/7089f5a00000/thing/service/signal/study" ;

typedef enum
{
  RF=1,
  IR=2,
}learnType_t;

uint8_t learnType = 0;
uint32_t learnKeyId = 0;
uint32_t learnProId = 0;
char learnDeviceId[24] = {0};

char subscribe_signalstudy_topic(void)
{
	memcpy( &SubSignalStudyTopic[4],gataway_product_id(),9);
	memcpy( &SubSignalStudyTopic[14],gateway_mac_address(),12);

	if( user_mqtt_subscribe( SubSignalStudyTopic )==0 )
	{
		printf("subscribe topic:%s\n",SubSignalStudyTopic);
		return 0;
	}
	return -1;
}

char is_signalstudy_topic_msg(char *topic, uint16_t topicLen)
{
	if( SearchSubStr( (uint8_t*)topic,topicLen,(uint8_t*) SIGNAL_STUDY_TOPIC,strlen(SIGNAL_STUDY_TOPIC) ) )
	{
		return TRUE ;
	}
	return FALSE;
}
/*
{
  "id": "123",//消息ID
  "time": 1524448722000,  //时间
  "data":{
   "signalType":"IR", //信号类型  IR\|RF
   "keyId": 12,  //按键ID
   "keyCode":"xx",
   "productId": "56789", //产品ID
   "deviceId": "123456", //设备ID
 }
}
*/
char signalstudy_msg_parse(char *msg,uint16_t msgLen)
{
	cJSON *msg_root = NULL;
	cJSON *data_json = NULL;

	msg_root= cJSON_Parse(msg);
	if( msg_root == NULL )
	{
		cJSON_Delete(msg_root);
		return -1;
	}

	data_json = cJSON_GetObjectItem(msg_root,"data");
	if( data_json!=NULL )
	{

		cJSON *signaltype = cJSON_GetObjectItem(data_json,"signalType");
		if( strcmp( signaltype->valuestring,"RF" )==0 )
		{
			learnType = RF;

		}else if( strcmp( signaltype->valuestring,"IR" )==0 )
		{
			learnType = IR;
		}else
		{
			learnType = 0;
		}

		cJSON *keyid = cJSON_GetObjectItem(data_json,"keyId");
		if( keyid!=NULL )
		{
			learnKeyId = keyid->valueint;
		}

		cJSON *proid = cJSON_GetObjectItem(data_json,"productId");
		if( proid!=NULL )
		{
			learnProId = GetAsciiValue( proid->valuestring );
		}

		cJSON *deviceid = cJSON_GetObjectItem(data_json,"deviceId");
		if( deviceid!=NULL )
		{
			memset(learnDeviceId,0,24);
			memcpy( learnDeviceId,deviceid->valuestring,strlen(deviceid->valuestring) );
		}

		if( learnType==RF )
		{
			rf_learn_start();
		}
	}
	cJSON_Delete(msg_root);
	return 0;
}
char signalstudy_msg_process( MessageData* data )
{
	if( is_signalstudy_topic_msg( data->topicName->lenstring.data, data->topicName->lenstring.len)==TRUE )
	{
		signalstudy_msg_parse( (char *)data->message->payload,data->message->payloadlen );
		return TRUE;
	}
	return FALSE;
}

/*
{
    "id": "123",  //消息ID
    "code": 0,    //0:成功  -1:失败
    "data":{
     "signalType":"IR", //信号类型  IR\|RF
     "keyId": 12,  //按键ID
     "keyCode":"xx",
     "productId": "56789", //产品ID
     "deviceId": "123456", //设备ID
     "value": [89,23,23,...] //学到的码值
    },
    "msg": "success",   //消息描述
}
*/
char publish_signalstudy_msg(uint8_t result,uint8_t *dat,uint8_t len)
{
	char id[36] = {0};
	char tembuf[12] = {0};
	cJSON *response_root = NULL;
	cJSON *data_json = NULL;

	response_root = cJSON_CreateObject();

	create_random_string( id,32 );
	cJSON_AddStringToObject( response_root,"id",id );

	cJSON_AddNumberToObject( response_root,"code",0 );

	data_json = cJSON_CreateObject();
	if( learnType==RF )
	{
		cJSON_AddStringToObject( data_json,"signalType","RF" );
	}else if( learnType==IR )
	{
		cJSON_AddStringToObject( data_json,"signalType","IR" );
	}

	cJSON_AddNumberToObject( data_json,"keyId",learnKeyId );

	cJSON_AddStringToObject( data_json,"keyCode","open" );

	NumberToStr( learnProId,(u8*)tembuf );
	cJSON_AddStringToObject( data_json,"productId",tembuf );

	cJSON_AddStringToObject( data_json,"deviceId",learnDeviceId );

	cJSON *value_json=NULL;
	//int *datArr= (int *)malloc( (len+1)*4 );
	//memset(datArr,0,(len+1)*4);
	//for(uint8_t z=0;z<len;z++ )
	//{
	//	*(datArr+z) = *(dat+z);
	//}
	char datArr[len][3];
	char *s[len];
	for(uint8_t z=0;z<len;z++ )
	{
		Hex2AsciiStr( datArr[z],*(dat+z) );
		s[z]= datArr[z];
	}
	value_json=cJSON_CreateStringArray( (const char**)s,len );
	cJSON_AddItemToObject(data_json,"value",value_json);

	cJSON_AddItemToObject(response_root,"data",data_json);

	if( result )
	{
		cJSON_AddStringToObject( response_root,"msg","success" );
	}else
	{
		cJSON_AddStringToObject( response_root,"msg","fail" );
	}

	char *response= cJSON_PrintUnformatted(response_root);
	if( user_mqtt_publishs( PubSignalStudyTopic,response )==0 )
	{
		printf("PubHashTopic: %s\n",response);
	}
	//cJSON_free(response);
	free(response);
	cJSON_Delete(response_root);
	learnType = 0;
	return 1;
}



















