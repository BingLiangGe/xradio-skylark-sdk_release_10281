/*
 * user_wifi.h
 *
 *  Created on: 2022年12月14日
 *      Author: Administrator
 */

#ifndef PROJECT_USER_APP_USER_WIFI_USER_WIFI_H_
#define PROJECT_USER_APP_USER_WIFI_USER_WIFI_H_

#include "includes.h"



extern uint8_t gucPlayVioceWifiConnect;

void mesh_data_connect(char *ssid, char *pwd);
//void wifi_reconnect(char *ssid, char *pwd);
void wifi_reconnect_default( uint16_t delay);

char wifi_connect_status(void);

uint8_t wifi_config_status(void);

void user_config_wifi(void);


int wifimgr_init(void);
void delete_wifi_info(void);

void wifi_config_process(void);

#endif /* PROJECT_USER_APP_USER_WIFI_USER_WIFI_H_ */

