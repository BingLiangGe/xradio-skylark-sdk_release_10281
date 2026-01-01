
#include "user_mqtt.h"

char SetId[36] = {0};

#define SET_TOPIC 	"thing/service/property/set"
#define PubSetTopic	"thing/service/property/set_reply"

char SubSetTopic[] = "sys/213350486/7089f5a00000/thing/service/property/set" ;

char subscribe_set_topic(void)
{
	memcpy( &SubSetTopic[4],gataway_product_id(),9);
	memcpy( &SubSetTopic[14],gateway_mac_address(),12);

	if( user_mqtt_subscribe( SubSetTopic )==0 )
	{
		printf("subscribe topic:%s\n",SubSetTopic);
		return 0;
	}
	return -1;
}

char is_set_topic_msg(char *topic, uint16_t topicLen)
{
	if( SearchSubStr( (uint8_t*)topic,topicLen,(uint8_t*) SET_TOPIC,strlen(SET_TOPIC) ) )
	{
		return TRUE ;
	}
	return FALSE;
}
/*
{
    "id": "123", //消息ID
    "time": 1524448722000, //时间
    "data": { //属性对象
        "productId":"56789",
        "deviceId":"123456",
        "properties":[{
            "identifier":"powerstate_1",
            "value":"0"
        }],//属性键
        ...
    }
}
*/

char set_msg_parse(char *msg,uint16_t msgLen)
{
	u8 save[160] = {0},i;
	u16 addr = 0;
	parse_properties_json( PUB_SET_MSG, msg,save );

	if( (save[7]==DANHUO_SW2_TYPE)||(save[7]==DANHUO_SW3_TYPE) )
	{
		if( save[16] )
		{
			uint8_t uniteCmd = 0;
			for( i=0;i<3;i++ )
			{
				if( save[i*16] )
				{
					if( save[i*16+6]==POWERSTATE_1 )
					{
						uniteCmd |= (0x02|(save[i*16+8]<<0));
					}else if( save[i*16+6]==POWERSTATE_2 )
					{
						uniteCmd |= (0x08|(save[i*16+8]<<2));
					}else if( save[i*16+6]==POWERSTATE_3 )
					{
						uniteCmd |= (0x20|(save[i*16+8]<<4));
					}
				}else break;
			}
			save[0] = 2;
			save[6] = UNITE_CONTROL;
			save[8] = uniteCmd;
			InsertData(MeshSendBuf,&save[0]);
			return 0;
		}
	}

	for( i=0;i<10;i++ )
	{
		if( save[i*16] )
		{
			if( (save[i*16+6]==POWERSTATE_1)||\
				(save[i*16+6]==POWERSTATE_2)||\
				(save[i*16+6]==POWERSTATE_3)||\
				(save[i*16+6]==POWERSTATE) )
			{
				addr = save[i*16+4] ;
				addr <<= 8;
				addr += save[i*16+5] ;
				if( addr<4 )
				{

				}else if( save[i*16+6]==POWERSTATE_2 )
				{
					addr += 1;
				}else if( save[i*16+6]==POWERSTATE_3 )
				{
					addr += 2;
				}
				sync_control_update(1, addr,save[i*16+8]);
			}
			if( save[i*16+7] )
			{
				InsertData(MeshSendBuf,&save[i*16]);
				if( (save[i*16+6]==WFLMODE)||(save[i*16+6]==WFL_LENGHT) )
				{
					save[(i*16)+3] = PUB_POST_MSG;
					InsertData(SendToServerDatas,&save[i*16]);
				}
			}else
			{
				relay_control( save[i*16+6],save[i*16+8] );
			}
		}else
		{
			break;
		}
	}
	return 0;
}
/*
const char testset[] = "{\"data\":{\"productId\":\"13299841\",\"deviceId\":\"1263f1c25f01\",\"properties\":[{\"identifier\":\"HSVColor\",\"value\":{\"Hue\":360,\"Saturation\":79,\"Value\":32}}]},\"id\":\"ac97dba8fc43493ca7748134896cf9d0\",\"time\":1673598673974}";
void testparseSET(void)
{
	set_msg_parse((char*)testset,strlen(testset));
}
*/
extern uint8_t  gucGetOutlineCmd;
char set_msg_process( MessageData* data )
{
	if( is_set_topic_msg( data->topicName->lenstring.data, data->topicName->lenstring.len)==TRUE )
	{
	#if defined(LOCK_GATEWAY)
		if(gucLockGateway == 0)
	#endif		
		{
			set_msg_parse( (char *)data->message->payload,data->message->payloadlen );
		}
		return TRUE;
	}
	return FALSE;
}

/*
{
    "id": "123", //消息ID
    "code": 0, //0:成功  -1:失败
    "data":  { //属性对象
        "productId":"56789",
        "deviceId":"123456",
        "properties":[{
            "identifier":"powerstate_1",
            "value":"0"
        }],//属性键
        ...
    },
    "msg": "success" //消息
}
*/
char publish_set_msg(uint8_t *info)
{
	if( *(info+3)==PUB_SET_MSG )
	{
		if( (*(info+0)==1)&&( GetPackTimeSpace(info)<10 ) )
		{
			return 1;
		}else if( (*(info+0)>1)&&( GetPackTimeSpace(info)<50 ) )
		{
			return 1;
		}
		if( *(info+0)==1 )
		{
			create_random_string( SetId,32 );
		}
		*(info+0) += 1;
		SetPackTime( info );
		if( *(info+0)>3 )
		{
			*(info+0) = 0;
		}

		if( pub_properties_json( PubSetTopic,SetId, info ) )
		{
			*(info+0) = 0;
		}
		return 1;
	}
	return 0;
}


