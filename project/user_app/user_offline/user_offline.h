/*
 * user_offline.h
 *
 *  Created on: 2023年4月7日
 *      Author: Administrator
 */

#ifndef PROJECT_USER_APP_USER_OFFLINE_USER_OFFLINE_H_
#define PROJECT_USER_APP_USER_OFFLINE_USER_OFFLINE_H_

#include "includes.h"

uint8_t request_offline_ir(void);

void device_list_init(void);

char requst_server_device_list(void);

char purifier_move_code(uint8_t *dat);

char offline_process(char *keywork,uint8_t len);

void request_device_list_process(u16 t);

void start_requst_list(u8 type);

//char requst_countdown_info(void);

#endif /* PROJECT_USER_APP_USER_OFFLINE_USER_OFFLINE_H_ */

