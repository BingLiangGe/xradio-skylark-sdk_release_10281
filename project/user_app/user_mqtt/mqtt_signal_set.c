/*
 * mqtt_signal_set.c
 *
 *  Created on: 2023年1月4日
 *      Author: Administrator
 */
#include "user_mqtt.h"

char SignalSetId[36] = {0};

#define SIGNAL_SET_TOPIC 	"thing/service/signal/set"
#define PubSignalSetTopic	"thing/service/signal/set_reply"

char SubSignalSetTopic[] = "sys/213350486/7089f5a00000/thing/service/signal/set" ;

uint8_t preIrBuf[256]={0};
uint32_t gulGetIrTime = 0;

uint8_t gucAirTempVal = 25;
extern uint8_t gucRequestOffolineIr;

char subscribe_signalset_topic(void)
{
	memcpy( &SubSignalSetTopic[4],gataway_product_id(),9);
	memcpy( &SubSignalSetTopic[14],gateway_mac_address(),12);

	if( user_mqtt_subscribe( SubSignalSetTopic )==0 )
	{
		printf("subscribe topic:%s\n",SubSignalSetTopic);
		return 0;
	}
	return -1;
}


char is_signalset_topic_msg(char *topic, uint16_t topicLen)
{
	if( SearchSubStr( (uint8_t*)topic,topicLen,(uint8_t*) SIGNAL_SET_TOPIC,strlen(SIGNAL_SET_TOPIC) ) )
	{
		return TRUE ;
	}
	return FALSE;
}
/*
{
	"id": "123", //消息ID
	"time": 1524448722000, //时间
	"data":
	{
		"signalType": "IR", //信号类型 IR|RF
		"signal": [89, 23, 23, ...],// 信号
		"extendData":
		{ //扩展参数(不一定都有)
			"encodeType":"xx",
			"zero":"xx",
			"sym":"xx",
			"syncHead":"xx"
		}
	}
}
 */
char signalset_msg_parse(char *msg,uint16_t msgLen)
{
	cJSON *msg_root = NULL;
	cJSON *id = NULL;
	cJSON *data_json = NULL;

	msg_root= cJSON_Parse(msg);
	if( msg_root == NULL )
	{
		cJSON_Delete(msg_root);
		return -1;
	}
	id = cJSON_GetObjectItem(msg_root,"id");
	if( id!=NULL )
	{
		u8 slen;
		slen = strlen(id->valuestring) ;
		memcpy( SignalSetId,id->valuestring,slen );
		SignalSetId[slen] = 0;
	}
	data_json = cJSON_GetObjectItem(msg_root,"data");
	if( data_json!=NULL )
	{
		cJSON *signaltype = cJSON_GetObjectItem(data_json,"signalType");
		uint8_t styep = 0;
		if( strcmp( signaltype->valuestring,"IR" )==0 )
		{
			styep = 1;
		}else if( strcmp( signaltype->valuestring,"RF" )==0 )
		{
			styep = 0x77;
		}

		cJSON *extend  = cJSON_GetObjectItem(data_json,"extendData");


		cJSON *signaldata = cJSON_GetObjectItem(data_json,"signal");
		int array_size =cJSON_GetArraySize(signaldata);
		uint8_t buf[array_size+20] ;

		cJSON *arrItem =NULL;
		for(int i=0;i<array_size;i++)
		{
			arrItem = cJSON_GetArrayItem(signaldata,i);
			if( arrItem->type== cJSON_String )
			{
				//buf[i] = GetAsciiValue( arrItem->valuestring );
				buf[i] = GetAsciiHexValue( arrItem->valuestring );
			}else
			{
				buf[i] = (uint8_t)(arrItem->valueint);
			}
		}
		if( array_size )
		{
			uint8_t saveDataFlag = 1;
			if( extend!=NULL )
			{
				cJSON *proType  = cJSON_GetObjectItem(extend,"topProductType");
				if( proType!=NULL  )
				{
					if( (strcmp(proType->valuestring,"airControl")==0)||(strcmp(proType->valuestring,"smoking_lights")==0)||(strcmp(proType->valuestring,"fan")==0) )
					{
						//print_time();printf("read.....%d\n",array_size);
						if( SearchSubStr(buf, array_size, preIrBuf, array_size) )
						{
							if( (OS_TicksToMSecs(OS_GetTicks())-gulGetIrTime)<3000 )
							{
								if(abnormal_offline_ir())
								{
									gucRequestOffolineIr=1;
								}
								else if( request_offline_ir() )
								{
									saveDataFlag = 0;
								}
							}
						}
						memcpy(preIrBuf,buf,array_size);
						gulGetIrTime = OS_TicksToMSecs(OS_GetTicks());
					}
				}
			}
			if( styep==0x77 )
			{
				cJSON *rftype =cJSON_GetObjectItem(extend,"type");
				if( rftype!=NULL )
				{
					if( strcmp(rftype->valuestring,"shutter")==0 )
					{
						cJSON *keycode = cJSON_GetObjectItem(extend,"keyCode");
						if( (strcmp(keycode->valuestring,"open")==0)||(strcmp(keycode->valuestring,"close")==0) )
						{
							buf[2] = 40;
						}else if( (strcmp(keycode->valuestring,"shadingOpen")==0)||(strcmp(keycode->valuestring,"shadingClose")==0) )
						{
							buf[2] = 3;
							save_shading_data( buf,array_size );
							saveDataFlag = 0;
						}
					}
				}
			}
			if( saveDataFlag )
			{
				save_signal_data( styep,buf,array_size );
			}
			/*if( styep==1 )
			{
				if( SearchSubStr(buf, array_size, preIrBuf, array_size) )
				{
					if( (OS_TicksToMSecs(OS_GetTicks())-gulGetIrTime)>2000 )
					{
						save_signal_data( styep,buf,array_size );
					}
				}else
				{
					save_signal_data( styep,buf,array_size );
				}
				memcpy(preIrBuf,buf,array_size);
				gulGetIrTime = OS_TicksToMSecs(OS_GetTicks());
			}else
			{
				save_signal_data( styep,buf,array_size );
			}*/

			//save_signal_data( styep,buf,array_size );
		}

		if( extend!=NULL )
		{
			uint8_t ps = 1;
			cJSON *power  = cJSON_GetObjectItem(extend,"powerstate");
			if( power!=NULL )
			{
				if(power->type==cJSON_Number)
				{
					ps = (uint8_t)(power->valueint);
				}else
				{
					ps = GetAsciiValue( power->valuestring );
				}
			}
			cJSON *tempe  = cJSON_GetObjectItem(extend,"temperature");
			if( ps&&(tempe!=NULL) )
			{
				uint8_t airTemp,workmode = 0;
				if(tempe->type==cJSON_Number)
				{
					airTemp = (uint8_t)(tempe->valueint);
				}else
				{
					airTemp = GetAsciiValue( tempe->valuestring );
				}
				cJSON *mode_json  = cJSON_GetObjectItem(extend,"workmode");
				if( mode_json!=NULL )
				{
					if(mode_json->type==cJSON_Number)
					{
						workmode = (uint8_t)(mode_json->valueint);
					}else
					{
						workmode = GetAsciiValue( mode_json->valuestring );
					}
				}
				if( airTemp<16 )
				{
					airTemp = 16 ;
				}else if( airTemp>30 )
				{
					airTemp = 30 ;
				}
				gucAirTempVal = airTemp;
				display_number( airTemp );

				switch(workmode)
				{
					case 0:
					case 3:
					  display_state_led(air_cold_led,lCD_OFF);
					  display_state_led(air_hot_led,lCD_OFF);
					  display_state_led(air_arefaction_led,lCD_OFF);
					  break;
					case 1:
					  display_state_led(air_cold_led,lCD_ON);
					  display_state_led(air_hot_led,lCD_OFF);
					  display_state_led(air_arefaction_led,lCD_OFF);
					break;
					case 2:
					  display_state_led(air_cold_led,lCD_OFF);
					  display_state_led(air_hot_led,lCD_OFF);
					  display_state_led(air_arefaction_led,lCD_ON);
					break;
					case 4:
					  display_state_led(air_cold_led,lCD_OFF);
					  display_state_led(air_hot_led,lCD_ON);
					  display_state_led(air_arefaction_led,lCD_OFF);
					  break;
				}
				//printf("display number %d\n",airTemp);
			}else if( ps==0 )
			{
				display_state_led(air_cold_led,lCD_OFF);
				display_state_led(air_hot_led,lCD_OFF);
				display_state_led(air_arefaction_led,lCD_OFF);
				display_no_number();
				turnoff_display();
			}
		}
	}
	cJSON_Delete(msg_root);
	return 0;
}


char signalset_msg_process( MessageData* data )
{
	if( is_signalset_topic_msg( data->topicName->lenstring.data, data->topicName->lenstring.len)==TRUE )
	{
		signalset_msg_parse( (char *)data->message->payload,data->message->payloadlen );
		return TRUE;
	}
	return FALSE;
}



void save_preirbuf( uint8_t *buf,uint8_t len )
{
	memcpy(preIrBuf,buf,len);
	gulGetIrTime = OS_TicksToMSecs(OS_GetTicks());
	//print_time();printf("save %d....\n",len);
}

uint8_t air_temp_val(void)
{
	return gucAirTempVal;
}












