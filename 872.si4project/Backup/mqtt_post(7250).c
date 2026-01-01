/*
 * mqtt_post.c
 *
 *  Created on: 2023年1月7日
 *      Author: Administrator
 */
#include "user_mqtt.h"

char PostId[36] = {0};

#define POST_TOPIC		"thing/event/property/post_reply"
#define PubPostTopic	"thing/event/property/post"

char SubPostTopic[] = "sys/213350486/7089f5a00000/thing/event/property/post_reply" ;


char subscribe_post_topic(void)
{
	memcpy( &SubPostTopic[4],gataway_product_id(),9);
	memcpy( &SubPostTopic[14],gateway_mac_address(),12);
	if( user_mqtt_subscribe( SubPostTopic )==0 )
	{
		printf("sub->%s\n",SubPostTopic);
		return 0;
	}
	return -1;
}

char is_post_topic_msg(char *topic, uint16_t topicLen)
{
	if( SearchSubStr( (uint8_t*)topic,topicLen,(uint8_t*) POST_TOPIC,strlen(POST_TOPIC) ) )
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
        },
        ...
        ]//属性键
    }
}
*/

//byte 0:次数，0和ff无效
//byte 1-2:时间，单位是0.1s
//byte 3:主题类型
//byte 4-5:id
//byte 6:identifier
//byte 7 :product type
//byte 8-15:value
char post_msg_parse(char *msg,uint16_t msgLen)
{
	u8 dat[48] = {0};
	u8 items = 0;
	*(msg+msgLen) = 0;
	items = parse_properties_json( PUB_POST_MSG,msg,dat);
	if( items )
	{
		u8 iden ;
		u16 addr;
		for( u8 i=0;i<items;i++ )
		{
			addr = dat[i*16+4] ;
			addr <<= 8 ;
			addr |= dat[i*16+5] ;
			iden = dat[i*16+6] ;
			clear_data_item( SendToServerDatas,PUB_POST_MSG,addr,iden);
		}
	}
	return 0;
}

char post_msg_process( MessageData* data )
{
	if( is_post_topic_msg( data->topicName->lenstring.data, data->topicName->lenstring.len)==TRUE )
	{
		post_msg_parse( (char *)data->message->payload,data->message->payloadlen );
		return TRUE;
	}
	return FALSE;
}

char publish_post_msg(uint8_t *info)
{
	if( *(info+3)==PUB_POST_MSG )
	{
		if( (*(info+0)>1)&&( GetPackTimeSpace(info)<50 ) )
		{
			return 1;
		}
		if( *(info+0)==1 )
		{
			create_random_string( PostId,32 );
		}
		*(info+0) += 1;
		SetPackTime( info );
		if( *(info+0)>3 )
		{
			*(info+0) = 0;
		}
		pub_properties_json( PubPostTopic,PostId,info );
		return 1;
	}
	return 0;
}










