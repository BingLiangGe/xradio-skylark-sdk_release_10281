/*
 * includes.h
 *
 *  Created on: 2022年12月14日
 *      Author: Administrator
 */

#ifndef PROJECT_USER_APP_INCLUDES_H_
#define PROJECT_USER_APP_INCLUDES_H_
#include "string.h"
#include "stddef.h"
#include "stdio.h"
#include "malloc.h"
#include "sys/sys_heap.h"

#include "user_typedef.h"
#include "user_wifi/user_wifi.h"
#include "user_mqtt/user_mqtt.h"
#include "user_port/user_port.h"
#include "user_data_handle/user_data_handle.h"
#include "user_flash/user_flash.h"
#include "user_mesh/user_mesh.h"
#include "user_mesh/mesh_provision.h"
#include "user_rf_ir/user_rf_ir.h"
#include "user_mesh/sig_mesh.h"
#include "user_display/user_display.h"
#include "audio_play.h"
#include "tone.h"
#include "user_common/user_common.h"
#include "user_offline/user_offline.h"
//#include "audio_record.h"

#define GATEWAY_SW_VERSION 			"1.0.129"
//#define GATEWAY_SW_VERSION 			"1.0.106"
//#define hotel_data_separate
//#define test_data_separate

//#define GATEWAY_TYPE			1 //1是平时网关，2是湖南棋云麻将馆网关，3是西方酒店网关，4是一家酒店网关,5岭捷国际酒店,6思瑞特智能酒店,7金钻大酒店,8延林大酒店 9、岭捷智能酒店10、旗山酒店 11\万达广场悦半湾酒店12\海天智能大酒店13\莲花地中海酒店14\御庭酒店\15同行者茶宿\16欧暇地中海
                                  //17洛阳百季艺术智能酒店
#define GATEWAY_TYPE			17

#if(GATEWAY_TYPE==1 )
#define GATEWAY_HW_VERSION			"1.1"
#define ENABLE_AIUI					1
#define LOCK_GATEWAY				0
#define LOCAL_LOCK_GATEWAY			0


#elif(GATEWAY_TYPE==2 )
#define GATEWAY_HW_VERSION			"1.3"
#define ENABLE_AIUI					0
#define LOCK_GATEWAY				0//117
#define LOCAL_LOCK_GATEWAY			0


#elif(GATEWAY_TYPE==3 )
#define GATEWAY_HW_VERSION			"1.4"
#define ENABLE_AIUI					1
#define LOCK_GATEWAY				1
#define LOCAL_LOCK_GATEWAY			0


#elif(GATEWAY_TYPE==4 )
#define GATEWAY_HW_VERSION			"1.5"
#define ENABLE_AIUI					1
#define LOCK_GATEWAY				1
#define LOCAL_LOCK_GATEWAY			0


#elif(GATEWAY_TYPE==5 )
#define GATEWAY_HW_VERSION			"1.6"
#define ENABLE_AIUI					1
#define LOCK_GATEWAY				1
#define LOCAL_LOCK_GATEWAY			0

//---------------------------------
#elif(GATEWAY_TYPE==6 )
#define GATEWAY_HW_VERSION			"1.7"
#define ENABLE_AIUI					1
#define LOCK_GATEWAY				0
#define LOCAL_LOCK_GATEWAY			1


#elif(GATEWAY_TYPE==7 )
#define GATEWAY_HW_VERSION			"1.8"
#define ENABLE_AIUI					1
#define LOCK_GATEWAY				1
#define LOCAL_LOCK_GATEWAY			0


#elif(GATEWAY_TYPE==8 )
#define GATEWAY_HW_VERSION			"1.9"
#define ENABLE_AIUI					1
#define LOCK_GATEWAY				1
#define LOCAL_LOCK_GATEWAY			0


#elif(GATEWAY_TYPE==9 )
#define GATEWAY_HW_VERSION			"2.0"
#define ENABLE_AIUI					1
#define LOCK_GATEWAY				1
#define LOCAL_LOCK_GATEWAY			0


#elif(GATEWAY_TYPE==10 )
#define GATEWAY_HW_VERSION			"2.1"
#define ENABLE_AIUI					1
#define LOCK_GATEWAY				1
#define LOCAL_LOCK_GATEWAY			0

#elif(GATEWAY_TYPE==11 )
#define GATEWAY_HW_VERSION			"2.2"
#define ENABLE_AIUI					1
#define LOCK_GATEWAY				0
#define LOCAL_LOCK_GATEWAY			0

#elif(GATEWAY_TYPE==12 )
#define GATEWAY_HW_VERSION			"2.3"
#define ENABLE_AIUI					1
#define LOCK_GATEWAY				1
#define LOCAL_LOCK_GATEWAY			0

#elif(GATEWAY_TYPE==13 )
#define GATEWAY_HW_VERSION			"2.4"
#define ENABLE_AIUI					1
#define LOCK_GATEWAY				0
#define LOCAL_LOCK_GATEWAY			0

#elif(GATEWAY_TYPE==14 )
#define GATEWAY_HW_VERSION			"2.5"
#define ENABLE_AIUI					1
#define LOCK_GATEWAY				0
#define LOCAL_LOCK_GATEWAY			0

#elif(GATEWAY_TYPE==15 )
#define GATEWAY_HW_VERSION			"2.6"
#define ENABLE_AIUI					1
#define LOCK_GATEWAY				0
#define LOCAL_LOCK_GATEWAY			0

#elif(GATEWAY_TYPE==16 )
#define GATEWAY_HW_VERSION			"2.7"
#define ENABLE_AIUI					1
#define LOCK_GATEWAY				1
#define LOCAL_LOCK_GATEWAY			0

#elif(GATEWAY_TYPE==17 )
#define GATEWAY_HW_VERSION			"2.8"
#define ENABLE_AIUI					1
#define LOCK_GATEWAY				0
#define LOCAL_LOCK_GATEWAY			0

#endif

#define DEBUG_ENABLE			1//1


#define BUF_ITEM			64
#define BUF_ITEM_LEN		16

typedef enum {
	SYS_POWERON				= 0,
	SYS_WATCHDOG_CHIP_RST	= 1,
	SYS_WATCHDOG_CPU_RST	= 2,
	SYS_SLEEP				= 3,
	SYS_STANDBY				= 4,
	SYS_HIBERNATION			= 5,
	SYS_REBOOT				= 6,
	SYS_CPU_RST				= 7,
	SYS_NVIC_RST			= 8,
}SystemStartupState;

typedef enum IDENTIFIER
{
	HSVCOLOR = 10,
	POWERSTATE_1,
	POWERSTATE_2,
	POWERSTATE_3,
	POWERSTATE,
	MODE,
	CURTAINPOSITION,
	STOP,
	BRIGHTNESS,
	COLORTEMPERATURE,
	WHOLEBEDLIFT,
	HEADCONTROL,
	FOOTCONTROL,
	PROVISION_OK,
	MESH_DELETE,
	BRIGHT_TEMP,
	MESH_SYNC_CONTROL,
	SECNE_TRIGGER_1,
	SECNE_TRIGGER_2,
	SECNE_TRIGGER_3,
	UNITE_CONTROL,
	WFLMODE,//流水灯模式
	WFL_LENGHT,//流水灯长度
        MAJIANG,
} identifier_t;

enum mesh_device_type_t
{
	ONE_WAY_SWITCH = 1,
	TWO_WAY_SWITCH,
	THREE_WAY_SWITCH,
	CURTAIN,
	BELT_LIGHT,
	RGB_LIGHT,
	RF_CONTROLER,
	SOCKET,
	THREE_WAY_SCENE,
	BED,
	CARD_SWITCH
};

extern uint8_t gucLockGateway;
extern uint8_t gucLocalLockGateway;

uint8_t is_wifi_connect(void);

void SysStartupStateInit(void);
uint8_t is_power_on(void);

uint16_t get_hw_version(void);

extern uint8_t gucLocalLockGateway;

uint16_t get_user_timetick(void);
uint16_t get_timetick_span(uint16_t startTime);

#endif /* PROJECT_USER_APP_INCLUDES_H_ */



