/*
 * user_common.h
 *
 *  Created on: 2023年2月17日
 *      Author: Administrator
 */
#ifndef __USER_COMMON_H
#define __USER_COMMON_H
#include "includes.h"

extern const char *iotx_ca_crt;

void sync_control_init(void);
void sync_control_update(uint8 type,uint16_t addr,uint8_t onoff);

void user_set_timestamp( long long timestamp );
long long user_get_timestamp();

/////////system cmd/////////////////////////////////////////////////
enum cmd_status cmd_system_sysinfo_exec(char *cmd);


uint16_t read_hw_version();
void write_hw_version(uint16_t version);
enum cmd_status cmd_hw_ver_exec(char *cmd);
/////////user ota/////////////////////////////////////////////////
void user_ota_init(char *url);

#endif





