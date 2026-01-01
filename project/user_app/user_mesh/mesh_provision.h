/*
 * mesh_provision.h
 *
 *  Created on: 2022年12月26日
 *      Author: Administrator
 */

#ifndef PROJECT_USER_APP_USER_MESH_MESH_PROVISION_H_
#define PROJECT_USER_APP_USER_MESH_MESH_PROVISION_H_

#include "includes.h"
void get_provision_on_flag(u8 *flag);

void start_provision_device(char *deviceId );
void get_network_sha_data(u8 code,char *did,char *shaStr);

#endif /* PROJECT_USER_APP_USER_MESH_MESH_PROVISION_H_ */
