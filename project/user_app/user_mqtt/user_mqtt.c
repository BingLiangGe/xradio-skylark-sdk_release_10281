/*
 * user_mqtt.c
 *
 *  Created on: 2022年12月14日
 *      Author: Administrator
 */
#include "user_typedef.h"
#include "kernel/os/os.h"
#include "kernel/os/os_thread.h"
#include <stdio.h>

#include "common/framework/platform_init.h"
#include "net/wlan/wlan.h"
#include "common/framework/net_ctrl.h"

#include "user_mqtt.h"


//byte 0:次数，0和ff无效
//byte 1-2:时间，单位是0.1s
//byte 3:主题类型
//byte 4-5:id
//byte 6:command
//byte 7-15:data
uint8_t SendToServerDatas[BUF_ITEM][BUF_ITEM_LEN]= {{0}};//保存要发送到后台的数据
uint8_t MqttPubBuf[1024] = {0};

static MQTTPacket_connectData mqtt_demo_connectData = MQTTPacket_connectData_initializer;
static Client mqtt_demo_client;
static Network mqtt_demo_network;

#ifdef hotel_data_separate
#define MQTT_DEMO_HOST_NAME "47.100.211.192"
#elif defined(test_data_separate)
#define MQTT_DEMO_HOST_NAME "47.100.238.205"
#else
#define MQTT_DEMO_HOST_NAME "47.107.86.36"
#endif
#define MQTT_DEMO_PORT      "1883"
//#define MQTT_DEMO_PASSWORD  "a37233885b9448c2cbf8a94c57a28b73"
//char SubWillTopic[] = "sys/213350486/7089f5a00000/will";
#define MQTT_DEMO_BUF_SIZE (3*1024)
#define MQTT_DEMO_MSG_TEXT "mqtt demo test"

void user_mqtt_msg_cb(MessageData* data);

char *send_buf = NULL;
char *recv_buf = NULL;

uint16_t gucGetMqttMsgTime = 0;

static char user_mqtt_parm_init(void)
{
	//memcpy( &SubWillTopic[4],gataway_product_id(),9);
	//memcpy( &SubWillTopic[14],gateway_mac_address(),12);

	/* init client id */
	mqtt_demo_connectData.clientID.cstring = gateway_mac_address();
	/* init keep alive interval */
	mqtt_demo_connectData.keepAliveInterval = 120; //
	/* enable session reuse */
	mqtt_demo_connectData.cleansession = 0;
	/* set mqtt version */
	mqtt_demo_connectData.MQTTVersion = 4; //Version of MQTT 3.1.1

	/* send/recv buffer must free when mqtt deinit */
	if( send_buf==NULL )
	{
		send_buf = (char*)malloc(MQTT_DEMO_BUF_SIZE);
		if (send_buf == NULL)
		{
			printf("no memory\n");
			return -1;
		}
	}
	if(recv_buf==NULL)
	{
		recv_buf = (char*)malloc(MQTT_DEMO_BUF_SIZE);
		if (recv_buf == NULL)
		{
			free(send_buf);
			printf("no memory\n");
			return -1;
		}
	}
	/**
	 * set will function, when this client disconnect,
	 * server will sent the message to every client in MQTT_DEMO_TOPIC
	 */
	//mqtt_demo_connectData.willFlag = 1;
	//mqtt_demo_connectData.will.topicName.cstring = SubWillTopic;
	//mqtt_demo_connectData.will.message.cstring = "mqtt connect";
	//mqtt_demo_connectData.will.retained = 0;
	//mqtt_demo_connectData.will.qos = 0;

	/* set username and password */
	mqtt_demo_connectData.username.cstring = gateway_mac_address();
	mqtt_demo_connectData.password.cstring = gateway_secret();

	/* init network */
	NewNetwork(&mqtt_demo_network);
	/* init mqtt client object */
	MQTTClient(&mqtt_demo_client, &mqtt_demo_network, 1000,
				(unsigned char*)send_buf, MQTT_DEMO_BUF_SIZE,
				(unsigned char*)recv_buf, MQTT_DEMO_BUF_SIZE);
	return 0;
}

static int user_mqtt_connect(char *host_name, char *host_port)
{
	int ret = -1;

	/* need connect the server in tcp level first, if use ssl, use TLSConnectNetwork() */
	ret = ConnectNetwork(&mqtt_demo_network, host_name, atoi(host_port));
	if (ret != 0)
	{
		printf("mqtt connect faild, ret:%d, host:%s, port:%s,%s,%s\n", ret, host_name, host_port,gateway_mac_address(),gateway_secret());
		return ret;
	}
	/* if tcp level connected, then connect mqtt level */
	if ((ret = MQTTConnect(&mqtt_demo_client, &mqtt_demo_connectData)) != 0)
	{
		printf("mqtt connect faild, ret:%d\n", ret);
		/* disconnect the tcp level */
		mqtt_demo_network.disconnect(&mqtt_demo_network);
		return ret;
	}
	return 0;
}

int user_mqtt_disconnect(void)
{
	int ret = -1;

	if (mqtt_demo_client.isconnected) {
		/* need disconnect mqtt level first */
		if ((ret = MQTTDisconnect(&mqtt_demo_client)) != 0)
			printf("mqtt disconnect fail, ret:%d\n", ret);
		/* then disconnect tcp level */
		mqtt_demo_network.disconnect(&mqtt_demo_network);
	}
	mqtt_demo_client.isconnected = 0;
	return ret;
}

uint8_t get_mqtt_connect_status(void)
{
	if( mqtt_demo_client.isconnected )
	{
		return 1;
	}
	return 0;
}

static int user_mqtt_unsubscribe(char *topic)
{
	int ret = -1;

	if (mqtt_demo_client.isconnected)
	{
		if ((ret = MQTTUnsubscribe(&mqtt_demo_client, topic)) != 0)
		{
			printf("mqtt unsubscribe faild, ret:%d\n", ret);
		}
	}
	return ret;
}

uint8_t have_subscribe_Topic(char *topic)
{
	uint8_t si = 0,topicLen = 0;

	topicLen = strlen(topic) ;
	for( si=0;si<MAX_MESSAGE_HANDLERS;si++ )
	{
		if( mqtt_demo_client.messageHandlers[si].topicFilter!=NULL )
		{
			if( SearchSubStr( (uint8_t*)topic,topicLen,(uint8_t*) mqtt_demo_client.messageHandlers[si].topicFilter,topicLen) )
			{
				return 1;
			}
		}
	}
	return 0;
}
int user_mqtt_subscribe(char *topic)
{
	int ret = -1;

	if( have_subscribe_Topic(topic) )
	{
		user_mqtt_unsubscribe(topic);
	}
	if (mqtt_demo_client.isconnected) {
		/* set the message callback */
		if ((ret = MQTTSubscribe(&mqtt_demo_client, topic, 2, user_mqtt_msg_cb)) != 0)
			printf("mqtt subscribe faild ret:%d\n", ret);
	}
	return ret;
}
/*
__nonxip_text int user_mqtt_publish(char *topic, char *msg)
{
	int ret = -1;
	u16 len;
	MQTTMessage message;

	len = strlen( msg );
	memcpy( MqttPubBuf, msg, len );
	MqttPubBuf[len] = 0;

	memset(&message, 0, sizeof(message));
	message.qos = 0;
	message.retained = 0; // disable retain the message in server
	message.payload = MqttPubBuf;
	message.payloadlen = len;

	if ((ret = MQTTPublish(&mqtt_demo_client, topic, &message)) != 0)
	{
		user_mqtt_disconnect();
		mqtt_demo_client.isconnected = 0;
		OS_MSleep(1000);
		printf("mqtt publish faild, ret:%d\n", ret);
	}
	return ret;
}
*/
int user_mqtt_publishs(char *topic, char *msg)
{
	int ret = -1;
	char top[128] ={0};
	u16 len;
	MQTTMessage message;

	len = strlen( msg );
	memcpy( MqttPubBuf, msg, len );
	MqttPubBuf[len] = 0;

	memset(&message, 0, sizeof(message));
	message.qos = 0;
	message.retained = 0; // disable retain the message in server
	message.payload = MqttPubBuf;
	message.payloadlen = len;

	sprintf(top,"sys/%s/%s/%s",gataway_product_id(),gateway_mac_address(),topic);
	if ((ret = MQTTPublish(&mqtt_demo_client, top, &message)) != 0)
	{
		user_mqtt_disconnect();
		mqtt_demo_client.isconnected = 0;
		OS_MSleep(1000);
		printf("mqtt publish faild, ret:%d\n", ret);
	}
	gucGetMqttMsgTime = get_user_timetick();
	return ret;
}
//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
uint8_t gucSubscribeTopicIdx = 1;
uint8_t gucSubscribeTopicCnt = 0;
void topic_subscribe_process(void)
{
	if(gucSubscribeTopicIdx==0)return;

	if( gucSubscribeTopicIdx==1 )// login topic
	{
		if( subscribe_login_topic()==0 )
		{
			gucSubscribeTopicIdx++;
			gucSubscribeTopicCnt = 0;
			return ;
		}else if( ++gucSubscribeTopicCnt>8 )
		{
			user_mqtt_disconnect();
			gucSubscribeTopicCnt = 0;
			gucSubscribeTopicIdx = 0;
		}
	}
	if( gucSubscribeTopicIdx==2 )// delete topic
	{
		if( subscribe_delete_topic()==0  )
		{
			gucSubscribeTopicIdx++;
			gucSubscribeTopicCnt = 0;
			return ;
		}else if( ++gucSubscribeTopicCnt>8 )
		{
			user_mqtt_disconnect();
			gucSubscribeTopicCnt = 0;
			gucSubscribeTopicIdx = 0;
		}
	}
	if( gucSubscribeTopicIdx==3 )// unbind topic
	{
		if( subscribe_unbind_topic()==0 )
		{
			gucSubscribeTopicIdx++;
			gucSubscribeTopicCnt = 0;
			return ;
		}else if( ++gucSubscribeTopicCnt>8 )
		{
			user_mqtt_disconnect();
			gucSubscribeTopicCnt = 0;
			gucSubscribeTopicIdx = 0;
		}
	}
	if( gucSubscribeTopicIdx==4 )// add topic
	{
		if( subscribe_add_topic()==0 )
		{
			gucSubscribeTopicIdx++;
			gucSubscribeTopicCnt = 0;
			return ;
		}else if( ++gucSubscribeTopicCnt>8 )
		{
			user_mqtt_disconnect();
			gucSubscribeTopicCnt = 0;
			gucSubscribeTopicIdx = 0;
		}
	}
	if( gucSubscribeTopicIdx==5 )// hash topic
	{
		if( subscribe_hash_topic()==0 )
		{
			gucSubscribeTopicIdx++;
			gucSubscribeTopicCnt = 0;
			return ;
		}else if( ++gucSubscribeTopicCnt>8 )
		{
			user_mqtt_disconnect();
			gucSubscribeTopicCnt = 0;
			gucSubscribeTopicIdx = 0;
		}
	}
	if( gucSubscribeTopicIdx==6 )// line topic
	{
		if( subscribe_line_topic()==0 )
		{
			gucSubscribeTopicIdx++;
			gucSubscribeTopicCnt = 0;
			return ;
		}else if( ++gucSubscribeTopicCnt>8 )
		{
			user_mqtt_disconnect();
			gucSubscribeTopicCnt = 0;
			gucSubscribeTopicIdx = 0;
		}
	}
	if( gucSubscribeTopicIdx==7 )// set topic
	{
		if( subscribe_set_topic()==0 )
		{
			gucSubscribeTopicIdx++;
			gucSubscribeTopicCnt = 0;
			return ;
		}else if( ++gucSubscribeTopicCnt>8 )
		{
			user_mqtt_disconnect();
			gucSubscribeTopicCnt = 0;
			gucSubscribeTopicIdx = 0;
		}
	}
	if( gucSubscribeTopicIdx==8 )// signalset topic
	{
		if( subscribe_signalset_topic()==0 )
		{
			gucSubscribeTopicIdx++;
			gucSubscribeTopicCnt = 0;
			return ;
		}else if( ++gucSubscribeTopicCnt>8 )
		{
			user_mqtt_disconnect();
			gucSubscribeTopicCnt = 0;
			gucSubscribeTopicIdx = 0;
		}
	}
	if( gucSubscribeTopicIdx==9 )// signalset topic
	{
		if( subscribe_post_topic()==0 )
		{
			gucSubscribeTopicIdx++;
			gucSubscribeTopicCnt = 0;
			return ;
		}else if( ++gucSubscribeTopicCnt>8 )
		{
			user_mqtt_disconnect();
			gucSubscribeTopicCnt = 0;
			gucSubscribeTopicIdx = 0;
		}
	}

	if( gucSubscribeTopicIdx==10 )//
	{
		if( subscribe_bind_topic()==0 )
		{
			gucSubscribeTopicIdx++;
			gucSubscribeTopicCnt = 0;
			return ;
		}else if( ++gucSubscribeTopicCnt>8 )
		{
			user_mqtt_disconnect();
			gucSubscribeTopicCnt = 0;
			gucSubscribeTopicIdx = 0;
		}
	}

	if( gucSubscribeTopicIdx==11 )//
	{
		if( subscribe_signalstudy_topic()==0  )
		{
			gucSubscribeTopicIdx++;
			gucSubscribeTopicCnt = 0;
			return ;
		}else if( ++gucSubscribeTopicCnt>8 )
		{
			user_mqtt_disconnect();
			gucSubscribeTopicCnt = 0;
			gucSubscribeTopicIdx = 0;
		}
	}
	if( gucSubscribeTopicIdx==12 )//
	{
		if( subscribe_no_exist_topic()==0 )
		{
			gucSubscribeTopicIdx++;
			gucSubscribeTopicCnt = 0;
			return ;
		}else if( ++gucSubscribeTopicCnt>8 )
		{
			user_mqtt_disconnect();
			gucSubscribeTopicCnt = 0;
			gucSubscribeTopicIdx = 0;
		}
	}
	if( gucSubscribeTopicIdx==13 )//
	{
		if( subscribe_restart_topic()==0 )
		{
			gucSubscribeTopicIdx++;
			gucSubscribeTopicCnt = 0;
			return ;
		}else if( ++gucSubscribeTopicCnt>8 )
		{
			user_mqtt_disconnect();
			gucSubscribeTopicCnt = 0;
			gucSubscribeTopicIdx = 0;
		}
	}
	if( gucSubscribeTopicIdx==14 )//
	{
		if( subscribe_event_delete_topic()==0 )
		{
			gucSubscribeTopicIdx++;
			gucSubscribeTopicCnt = 0;
			return ;
		}else if( ++gucSubscribeTopicCnt>8 )
		{
			user_mqtt_disconnect();
			gucSubscribeTopicCnt = 0;
			gucSubscribeTopicIdx = 0;
		}
	}
	if( gucSubscribeTopicIdx==15 )//
	{
		if( subscribe_oat_topic()==0 )
		{
			gucSubscribeTopicIdx++;
			gucSubscribeTopicCnt = 0;
			return ;
		}else if( ++gucSubscribeTopicCnt>8 )
		{
			user_mqtt_disconnect();
			gucSubscribeTopicCnt = 0;
			gucSubscribeTopicIdx = 0;
		}
	}
	if( gucSubscribeTopicIdx==16 )//
	{
		if( subscribe_scan_topic()==0 )
		{
			gucSubscribeTopicIdx++;
			gucSubscribeTopicCnt = 0;
			return ;
		}else if( ++gucSubscribeTopicCnt>8 )
		{
			user_mqtt_disconnect();
			gucSubscribeTopicCnt = 0;
			gucSubscribeTopicIdx = 0;
		}
	}
	if( gucSubscribeTopicIdx==17 )//
	{
		if( subscribe_music_topic()==0 )
		{
			gucSubscribeTopicIdx++;
			gucSubscribeTopicCnt = 0;
			return ;
		}else if( ++gucSubscribeTopicCnt>8 )
		{
			user_mqtt_disconnect();
			gucSubscribeTopicCnt = 0;
			gucSubscribeTopicIdx = 0;
		}
	}
	if( gucSubscribeTopicIdx==18 )//
	{
		if( subscribe_update_topic()==0 )
		{
			gucSubscribeTopicIdx++;
			gucSubscribeTopicCnt = 0;
			return ;
		}else if( ++gucSubscribeTopicCnt>8 )
		{
			user_mqtt_disconnect();
			gucSubscribeTopicCnt = 0;
			gucSubscribeTopicIdx = 0;
		}
	}
	if( gucSubscribeTopicIdx==19 )//
	{
		if( subscribe_reset_topic()==0 )
		{
			gucSubscribeTopicIdx++;
			gucSubscribeTopicCnt = 0;
			return ;
		}else if( ++gucSubscribeTopicCnt>8 )
		{
			user_mqtt_disconnect();
			gucSubscribeTopicCnt = 0;
			gucSubscribeTopicIdx = 0;
		}
	}
	if( gucSubscribeTopicIdx==20 )//
	{
		if( subscribe_clock_topic()==0 )
		{
			gucSubscribeTopicIdx++;
			gucSubscribeTopicCnt = 0;
			return ;
		}else if( ++gucSubscribeTopicCnt>8 )
		{
			user_mqtt_disconnect();
			gucSubscribeTopicCnt = 0;
			gucSubscribeTopicIdx = 0;
		}
	}
	if( gucSubscribeTopicIdx==21 )//
	{
		if( subscribe_code_topic()==0 )
		{
			gucSubscribeTopicIdx++;
			gucSubscribeTopicCnt = 0;
			return ;
		}else if( ++gucSubscribeTopicCnt>8 )
		{
			user_mqtt_disconnect();
			gucSubscribeTopicCnt = 0;
			gucSubscribeTopicIdx = 0;
		}
	}
	if( gucSubscribeTopicIdx==22 )//
	{
		if( subscribe_network_topic()==0 )
		{
			gucSubscribeTopicIdx++;
			gucSubscribeTopicCnt = 0;
			return ;
		}else if( ++gucSubscribeTopicCnt>8 )
		{
			user_mqtt_disconnect();
			gucSubscribeTopicCnt = 0;
			gucSubscribeTopicIdx = 0;
		}
	}
	if( gucSubscribeTopicIdx==23 )//
	{
		if( subscribe_bindsucc_topic()==0 )
		{
			gucSubscribeTopicIdx++;
			gucSubscribeTopicCnt = 0;
			return ;
		}else if( ++gucSubscribeTopicCnt>8 )
		{
			user_mqtt_disconnect();
			gucSubscribeTopicCnt = 0;
			gucSubscribeTopicIdx = 0;
		}
	}
	if( gucSubscribeTopicIdx==24 )//
	{
		if( subscribe_subdev_topic()==0 )
		{
			gucSubscribeTopicIdx++;
			gucSubscribeTopicCnt = 0;
			//node_delay_post();//jeff
			return ;
		}else if( ++gucSubscribeTopicCnt>8 )
		{
			user_mqtt_disconnect();
			gucSubscribeTopicCnt = 0;
			gucSubscribeTopicIdx = 0;
		}
	}



	//if( gucSubscribeTopicIdx>19 )
	//if( gucSubscribeTopicIdx>20 )
	if( gucSubscribeTopicIdx>24 )
	{
		OS_MSleep( 1000 );
		gucGetMqttMsgTime = get_user_timetick();
		//publish_device_version(0,0,0, 0);
		request_login_info();
		start_requst_list(0);
		#if( LOCK_GATEWAY==1 )
		request_gateway_lock_status();
		#endif
		gucSubscribeTopicIdx = 0;
	}
}

void mqtt_msg_process( MessageData* data )
{
	if( login_msg_process( data ) )
	{

	}else if( delete_msg_process( data ) )
	{

	}else if( event_delete_msg_process( data ) )
	{

	}else if( unbind_msg_process( data ) )
	{

	}else if( add_msg_process( data ) )
	{

	}else if( hash_msg_process( data ) )
	{

	}else if( line_msg_process( data ) )
	{

	}else if( set_msg_process( data ) )
	{

	}else if( post_msg_process( data ) )
	{

	}else if( signalset_msg_process( data ) )
	{

	}else if( bind_msg_process( data ) )
	{

	}else if( signalstudy_msg_process( data ) )
	{

	}else if( no_exist_msg_process( data ) )
	{

	}else if( restart_msg_process( data ) )
	{

	}else if( ota_msg_process( data ) )
	{

	}else if( scan_msg_process( data ) )
	{

	}else if( music_msg_process( data ) )
	{

	}else if( update_msg_process( data ) )
	{

	}else if( reset_msg_process( data ) )
	{

	}else if( clock_msg_process( data ) )
	{

	}else if( code_msg_process( data ) )
	{

	}else if( network_msg_process( data ) )
	{

	}else if( bindsucc_msg_process( data ) )
	{

	}
	else if( subdev_msg_process( data ) )
	{
	
	}

	
}
extern int aiui_get_state(void);
uint8_t gucFindServerDataIdx=0;
void mqtt_reply_precess(void)
{
	if( (!aiui_get_state())&&(get_timetick_span(gucGetMqttMsgTime)>10)&&\
		FindCorretDataIndex( SendToServerDatas,BUF_ITEM, &gucFindServerDataIdx) )
	{
		uint8_t delay = 30 ;
		while( gucFlashOprateFlag && delay )
		{
			OS_MSleep(100);
			delay--;
		}

		if( publish_hash_msg( SendToServerDatas[gucFindServerDataIdx] ) )
		{

		}else if( publish_add_msg( SendToServerDatas[gucFindServerDataIdx] ) )
		{

		}else if(publish_delete_msg( SendToServerDatas[gucFindServerDataIdx] ) )
		{

		}else if(publish_line_msg( SendToServerDatas[gucFindServerDataIdx] ) )
		{

		}else if(publish_set_msg( SendToServerDatas[gucFindServerDataIdx] ) )
		{

		}else if(publish_post_msg( SendToServerDatas[gucFindServerDataIdx] ) )
		{

		}else if(publish_event_delete_msg( SendToServerDatas[gucFindServerDataIdx] ) )
		{

		}else if(publish_ota_msg( SendToServerDatas[gucFindServerDataIdx] ) )
		{

		}else if(publish_bind_msg( SendToServerDatas[gucFindServerDataIdx] ) )
		{

		}else if(publish_login_msg( SendToServerDatas[gucFindServerDataIdx] ) )
		{

		}else if(publish_music_msg( SendToServerDatas[gucFindServerDataIdx] ) )
		{

		}else if(publish_clock_msg( SendToServerDatas[gucFindServerDataIdx] ) )
		{

		}else if(publish_code_msg( SendToServerDatas[gucFindServerDataIdx] ) )
		{

		}else if(publish_network_msg( SendToServerDatas[gucFindServerDataIdx] ) )
		{

		}else if(publish_bindsucc_msg( SendToServerDatas[gucFindServerDataIdx] ) )
		{

		}else if(publish_subdev_msg( SendToServerDatas[gucFindServerDataIdx] ) )
		{

		}		

		gucGetMqttMsgTime = get_user_timetick();
		gucFindServerDataIdx++;
	}else
	{
		request_device_list_process( gucGetMqttMsgTime );
	}
}
///////////////////////////////////////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////////////////////////////
void user_mqtt_msg_cb(MessageData* data)
{
#if( DEBUG_ENABLE )
	if( (data->message->payloadlen)<800 )
	{
		printf("topic: %.*s\nmsg: %.*s\n", data->topicName->lenstring.len,data->topicName->lenstring.data, data->message->payloadlen,(char *)data->message->payload);
	}else
	{
		printf("topic: %.*s,msg len:%d\n", data->topicName->lenstring.len,data->topicName->lenstring.data, data->message->payloadlen);
	}
#endif
	gucGetMqttMsgTime = get_user_timetick();
	mqtt_msg_process( data );
}
uint8_t gucMqttConCnt = 0;
void user_mqtt_data_thread(void *arg)
{
	int conRet = 0;
	OS_MSleep(1000);

	while(1)
	{
		if (mqtt_demo_client.isconnected)
		{
			if( gucSubscribeTopicIdx==0 )
			{
				post_heartbeat_process();
				loading_time_process();
				//post_devices_process();
				mqtt_reply_precess();
			}
		}else if( wifi_connect_status() )
		{
			OS_MSleep(2000);
			print_time();printf("mqtt start connect...\n");
			user_mqtt_parm_init();
			gucFlashOprateFlag = 1;
			conRet = user_mqtt_connect( MQTT_DEMO_HOST_NAME,MQTT_DEMO_PORT);
			gucFlashOprateFlag = 0;
			if( conRet==0 )
			{
				if( gucPlayVioceWifiConnect )
				{
					if( GATEWAY_TYPE==1 )
					{
						user_soundplayer_play( TONE_ID_14 );
					}
					gucPlayVioceWifiConnect = 0;
				}
				mqtt_demo_client.isconnected = 1;
				gucSubscribeTopicIdx = 1;
				gucSubscribeTopicCnt = 0;
				post_devices_online();
				printf("mqtt connect ..............\n");
				gucMqttConCnt = 0;
			}else
			{
				gucMqttConCnt++;
				if(gucMqttConCnt>1)
				{
					wifi_reconnect_default( 200 );
					gucMqttConCnt = 0;
				}
			}
		}
		OS_MSleep(20);
	}
}

//uint8_t gucMqttConFailCnt = 0;
//uint16_t guiMqttConFailTime = 0;
uint32_t secTime = 0;
uint16_t oneSecTime = 0;
void user_mqtt_connect_thread(void *arg)
{
	int conRet = 0;
	OS_MSleep(1000);

	while(1)
	{
		if ( mqtt_demo_client.isconnected )
		{
			if( gucSubscribeTopicIdx )
			{
				topic_subscribe_process();
			}else if( MQTTYield(&mqtt_demo_client, 3000) != 0)
			{
				printf("mqtt yield err, ret\n" );
				user_mqtt_disconnect();
			}
			OS_MSleep(100);
		}else
		{
			OS_MSleep(100);
		}

		if( get_timetick_span(oneSecTime)>49 )
		{
			oneSecTime = get_user_timetick();
		}

	}
}

static OS_Thread_t user_mqtt_data_thread_handle;
static OS_Thread_t user_mqtt_connect_thread_handle;
void user_mqtt_init(void)
{
	OS_ThreadCreate( &user_mqtt_connect_thread_handle,"user_mqtt_connect",user_mqtt_connect_thread,NULL,5,4096 );
	OS_ThreadCreate( &user_mqtt_data_thread_handle,"user_mqtt_data",user_mqtt_data_thread,NULL,3,6144 );
}

