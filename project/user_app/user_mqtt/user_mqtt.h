/*
 * user_mqtt.h
 *
 *  Created on: 2022年12月14日
 *      Author: Administrator
 */

#ifndef PROJECT_USER_APP_USER_MQTT_USER_MQTT_H_
#define PROJECT_USER_APP_USER_MQTT_USER_MQTT_H_

#include "includes.h"
#include "net/mqtt/MQTTClient-C/MQTTClient.h"
#include "cjson/cJSON.h"

extern uint8_t SendToServerDatas[64][16];
extern uint8_t MqttPubBuf[1024];


#define	PUB_HASH_MSG					1
#define PUB_ADD_MSG						2
#define PUB_DELETE_MSG					3
#define PUB_LINE_MSG					4
#define PUB_SET_MSG						5
#define PUB_SIGNAL_SET_MSG				6
#define PUB_POST_MSG					7
#define MQTT_DELETE_MSG					8
#define PUB_EVENT_DELETE_MSG			9
#define PUB_DEVICE_VERSION				10
#define PUB_BIND_MSG					11
#define PUB_LOGIN_MSG					12
#define PUB_MUSIC_MSG					13
#define PUB_CLOCK_MSG					14
#define PUB_CODE_MSG					15
#define PUB_NETWORK_MSG					16
#define PUB_BINDSUCC_MSG				17
#define PUB_SUBDEV_MSG				    18


extern uint32_t gulAddPid;

/////user_mqtt.c////////////////////////////////////////////////////////////////////////////
uint8_t get_mqtt_connect_status(void);

int user_mqtt_disconnect(void);
int user_mqtt_subscribe(char *topic);
//int user_mqtt_publish(char *topic, char *msg);
int user_mqtt_publishs(char *topic, char *msg);
void user_mqtt_init(void);

/////properties json/////////////////////////////////////////////////////////////////////////////////
uint8_t *get_Wfl_mode_data(uint8_t idx);
char parse_properties_json( u8 msgType, char *msg, u8 *dat);
char pub_properties_json( char *topic,char *SetId, u8 *info );

/////////login topic/////////////////////////////////////////////////////////
char subscribe_login_topic(void);
char login_msg_process( MessageData* data );
char publish_login_msg(uint8_t *info);
void request_login_info(void);
void loading_time_process(void);

////////delect topic///////////////////////////////////////////////////////////////
char subscribe_delete_topic(void);
char delete_msg_process( MessageData* data );
char publish_delete_msg(uint8_t *info);
void publish_delete_result(char result,u32 pid, u8 *did);
void reset_mesh_process(void);

////////event delect topic///////////////////////////////////////////////////////////////
char subscribe_event_delete_topic(void);
char event_delete_msg_process( MessageData* data );
char publish_event_delete_msg(uint8_t *info);
void publish_event_delete_result( uint16_t addr);
void clear_event_publish_delete_result( char *strDid );

////////unbind topic//////////////////////////////////////////////////////////////////////////
char subscribe_unbind_topic(void);
char unbind_msg_process( MessageData* data );

////////add topic//////////////////////////////////////////////////////////////////////////
char subscribe_add_topic(void);
char add_msg_process( MessageData* data );
char publish_add_msg(uint8_t *info);
void publish_add_result(char result,u32 pid, u8 *did);


///////hash topic////////////////////////////////////////////////////////////////////////////////////
char subscribe_hash_topic(void);
char hash_msg_process( MessageData* data );
char publish_hash_msg(uint8_t *info);
void request_device_info(uint8_t nodeIdx, uint8_t *mac);
void request_device_info1(uint8_t nodeIdx, uint8_t *mac);
//void request_device_info(uint8_t *mac);

/////line topic////////////////////////////////////////////////////////////////////////////////////////////////
char subscribe_line_topic(void);
char line_msg_process( MessageData* data );
char publish_line_msg(uint8_t *info);
uint8_t post_device_online_status(u16 elementAddr,u8 productType,u8 onlineStatus);
void post_heartbeat_process(void);

/////set topic//////////////////////////////////////////////////////////////////////////////////////
char subscribe_set_topic(void);
char set_msg_process( MessageData* data );
char publish_set_msg(uint8_t *info);

//////signal set///////////////////////////////////////////////////////////////
char subscribe_signalset_topic(void);
char signalset_msg_process( MessageData* data );
void save_preirbuf( uint8_t *buf,uint8_t len );

uint8_t air_temp_val(void);

/////qmtt post/////////////////////////////////////////////////////////////////////////
char subscribe_post_topic(void);
char post_msg_process( MessageData* data );
char publish_post_msg(uint8_t *info);

////////mqtt bind/////////////////////////////////////////////////////////////////////////////////
char subscribe_bind_topic(void);
char bind_msg_process( MessageData* data );
char publish_bind_msg(uint8_t *info);

/////mqtt signal study//////////////////////////////////////////////////////////////////////////////////
char subscribe_signalstudy_topic(void);
char signalstudy_msg_process( MessageData* data );
char publish_signalstudy_msg(uint8_t result,uint8_t *dat,uint8_t len);

/////no exist/////////////////////////////////////////////////////////////////////////////
uint8_t GetGwBindStatus(void);
char subscribe_no_exist_topic(void);
char no_exist_msg_process( MessageData* data );
/////restart/////////////////////////////////////////////////////////////////////////////
char subscribe_restart_topic(void);
char restart_msg_process( MessageData* data );
/////mqtt_ota/////////////////////////////////////////////////////////////////////////////
char subscribe_oat_topic(void);
char ota_msg_process( MessageData* data );
char publish_ota_msg(uint8_t *info);
void publish_device_version(uint16_t addr,u8 tpye,u8 hw, u8 sw);

///////matt scan///////////////////////////////////////////////////////////////////////////
char subscribe_scan_topic(void);
char scan_msg_process( MessageData* data );

///////matt music///////////////////////////////////////////////////////////////////////////
char subscribe_music_topic(void);
char music_msg_process( MessageData* data );
char publish_music_msg(uint8_t *info);
void upload_music_list(void);

///////matt update///////////////////////////////////////////////////////////////////////////
char subscribe_update_topic(void);
char update_msg_process( MessageData* data );

///////mqtt reset////////////////////////////////////////////////////////
char subscribe_reset_topic(void);
char reset_msg_process( MessageData* data );

///////mqtt clock////////////////////////////////////////////////////////
char subscribe_clock_topic(void);
char clock_msg_process( MessageData* data );
char publish_clock_msg(uint8_t *info);
void request_gateway_lock_status(void);


#endif /* PROJECT_USER_APP_USER_MQTT_USER_MQTT_H_ */



