/*
 * mqtt_ota.c
 *
 *  Created on: 2023年2月23日
 *      Author: Administrator
 */
#include "user_mqtt.h"

#define OTA_TOPIC		"thing/service/topology/ota"
#define PubOtaTopic		"thing/service/topology/ota_reply"

char SubOtaTopic[] = "sys/213350486/7089f5a00000/thing/service/topology/ota" ;

uint16_t   player_delay_replay=0;


char subscribe_oat_topic(void)
{
	memcpy( &SubOtaTopic[4],gataway_product_id(),9);
	memcpy( &SubOtaTopic[14],gateway_mac_address(),12);
	if( user_mqtt_subscribe( SubOtaTopic )==0 )
	{
		printf("sub->%s\n",SubOtaTopic);
		return 0;
	}
	return -1;
}

char is_ota_topic_msg(char *topic, uint16_t topicLen)
{
	if( SearchSubStr( (uint8_t*)topic,topicLen,(uint8_t*) OTA_TOPIC,strlen(OTA_TOPIC) ) )
	{
		return TRUE ;
	}
	return FALSE;
}


long long ltimetick = 0;
long long  gettimetick(void)
{
	return ltimetick ;
}

char ota_msg_parse(char *msg,uint16_t msgLen)
{
	cJSON *msg_root = NULL;
	msg_root= cJSON_Parse(msg);
	if( msg_root == NULL )
	{
		return -1;
	}
	cJSON *time_json = cJSON_GetObjectItem(msg_root,"time");
	if( time_json!=NULL )
	{
		ltimetick = (long long)(time_json->valuedouble);
		user_set_timestamp( time_json->valuedouble );
		//user_set_timestamp( time_json->valuedouble );
		//printf("curent time-> %08x%08x\n",(uint32_t)(ltimetick>>32),(uint32_t)(ltimetick>>0) );
	}

#if defined(LOCK_GATEWAY)

	cJSON *en_json = cJSON_GetObjectItem(msg_root,"enable");
	if( en_json!=NULL )
	{
		uint8_t enable = 0;
		enable = en_json->valueint;
		if( enable!=gucLockGateway )
		{
			gucLockGateway = enable ;
			if( write_key( "GWLK",&gucLockGateway,1 )==0 )
			{
				write_key( "GWLK",&gucLockGateway,1 );
			}
			if( gucLockGateway )
			{
				relay_control( POWERSTATE_1,0 );
				relay_control( POWERSTATE_2,0 );
			}
		}
                replay_gateway_lock_status(enable);
	}
#endif
	cJSON *path_json = cJSON_GetObjectItem(msg_root,"filepath");
	cJSON *hw_json = cJSON_GetObjectItem(msg_root,"hardwareversion");
	cJSON *sw_json = cJSON_GetObjectItem(msg_root,"softwareversion");
	if( (path_json!=NULL)&&(sw_json!=NULL) )
	{
		uint8_t hwStrLen,swStrLen;
		hwStrLen = strlen(GATEWAY_HW_VERSION);
		swStrLen = strlen(GATEWAY_SW_VERSION);
		printf( "hw:%s,sw:%s\n",hw_json->valuestring,sw_json->valuestring );
#if 1
		if( (SearchSubStr( (uint8_t *)GATEWAY_SW_VERSION, swStrLen, (uint8_t *)(sw_json->valuestring) , swStrLen)==0) &&\
			SearchSubStr( (uint8_t *)GATEWAY_HW_VERSION, hwStrLen, (uint8_t *)(hw_json->valuestring) , hwStrLen)	)
#else//force update
		if( (SearchSubStr( (uint8_t *)GATEWAY_SW_VERSION, swStrLen, (uint8_t *)(sw_json->valuestring) , swStrLen)==0))
#endif
		{
			char newVer[8] = {0 };
			char nowVer[8] = {0};
			char cmp;
			int dif = 0;
			memcpy(newVer,sw_json->valuestring,7);
			memcpy(nowVer,GATEWAY_SW_VERSION,7);
			for( cmp=0;cmp<7;cmp++ )
			{
				dif = (newVer[cmp]-nowVer[cmp]);
				if( (dif>0)||(dif<0) )
				{
					break;
				}
			}
			if( dif> 0 )
			{
				//printf("ota file:%s\n",path_json->valuestring);
				//printf("topic: %.*s\nmsg: %.*s\n",100,path_json->valuestring );
				user_ota_init( path_json->valuestring );
			}
		}

	}

#if 0
		cJSON *code_json = cJSON_GetObjectItem(msg_root,"code");
#else
		cJSON *code_json = cJSON_GetObjectItem(msg_root,"url");
#endif
		if( code_json!=NULL )
		{
	   #if 0
			printf("-------%d,\n",code_json->valueint);
			if( ((code_json->valueint)>0)&&((code_json->valueint)<51) )
			{
				user_soundplayer_play( code_json->valueint );
			}
	  #else
			//printf("-------%s,\n",code_json->valuestring);
			player_delay_replay = 500;
			aiui_toneplayer_play(code_json->valuestring);
	  #endif
		}

	cJSON_Delete(msg_root);
	return 0;
}


char ota_msg_process( MessageData* data )
{
	if( is_ota_topic_msg( data->topicName->lenstring.data, data->topicName->lenstring.len)==TRUE )
	{
		ota_msg_parse( (char *)data->message->payload,data->message->payloadlen );
		return TRUE;
	}
	return FALSE;
}

void srv_player_stop_replay(void)
{
	if(player_delay_replay)
	{
		player_delay_replay--;
		if(player_delay_replay == 0)
		{
			replay_gateway_player_stop();
		}
	}
}

char publish_ota_msg(uint8_t *info)
{
	if( *(info+3)==PUB_DEVICE_VERSION )
	{
		if( GetPackTimeSpace(info)<30  )
		{
			return 1;
		}
		char temBuf[20]={0};
		uint16_t addr = 0;
		cJSON *response_root = NULL;
		response_root = cJSON_CreateObject();

		get_product_string( *(info+7),temBuf );
		cJSON_AddStringToObject( response_root,"productId",temBuf );

		addr = *(info+4);addr <<= 8;
		addr |= *(info+5);
		if( addr==0 )
		{
			cJSON_AddStringToObject( response_root,"deviceId",gateway_mac_address() );
			cJSON_AddStringToObject( response_root,"hardwareversion",GATEWAY_HW_VERSION );
			cJSON_AddStringToObject( response_root,"softwareversion",GATEWAY_SW_VERSION );
			cJSON_AddStringToObject( response_root,"bluetoothversion","1.06" );
		}else
		{
			get_element_didStr( addr,temBuf );
			cJSON_AddStringToObject( response_root,"deviceId",temBuf );
			NumberToStr(*(info+8),temBuf);
			cJSON_AddStringToObject( response_root,"hardwareversion",temBuf );
			NumberToStr(*(info+9),temBuf);
			cJSON_AddStringToObject( response_root,"softwareversion",temBuf );
			cJSON_AddStringToObject( response_root,"bluetoothversion","1.06" );
		}
		cJSON_AddStringToObject( response_root,"msg","success" );

		cJSON_AddStringToObject( response_root,"action","true" );
		if( *(info+10)==0 )
		{
			cJSON_AddNumberToObject(response_root,"code",0);
		}else
		{
			cJSON_AddNumberToObject(response_root,"code",-1);
		}
		char *response= cJSON_PrintUnformatted(response_root);
		if( user_mqtt_publishs( PubOtaTopic,response )==0 )
		{
			*(info+0) = 0;
			#if( DEBUG_ENABLE )
			printf("PubotaTopic: %s\n",response);
			#endif
		}
		//cJSON_free(response);
		free(response);
		cJSON_Delete(response_root);
		return 1;
	}
	return 0;
}

void publish_device_version(uint16_t addr,u8 tpye,u8 hw, u8 sw)
{
	u8 item[16] = {0};

	item[0] = 1;
	SetPackTime(item);
	item[3] = PUB_DEVICE_VERSION;
	item[4] = (u8)(addr>>8);
	item[5] = (u8)(addr>>0);
	item[6] = 1;
	////pid///////////////////////
	item[7] = tpye;
	////did///////////////////////////////
	item[8] = hw;
	item[9] = sw;
	InsertData(SendToServerDatas,item);
}
