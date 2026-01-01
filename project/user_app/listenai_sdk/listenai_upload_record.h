/*
 * listenai_upload_record.h
 *
 *  Created on: 2023年3月17日
 *      Author: Administrator
 */

#ifndef PROJECT_USER_APP_LISTENAI_SDK_LISTENAI_UPLOAD_RECORD_H_
#define PROJECT_USER_APP_LISTENAI_SDK_LISTENAI_UPLOAD_RECORD_H_

#include "includes.h"
#include "listenai_record.h"


//#include "listenai_record.h"
uint8_t get_record_status(void);

int listenai_upload_record_start(char *host, int duration, int ch);
int listenai_upload_record_stop();
void listenai_tcp_upload_audio(listen_record_data_t *audio);

//enum cmd_status cmd_listen_upload_record_exec(char *cmd);
enum cmd_status cmd_listen_exec(char *cmd);


#endif /* PROJECT_USER_APP_LISTENAI_SDK_LISTENAI_UPLOAD_RECORD_H_ */
