/*
 * user_mesh.h
 *
 *  Created on: 2022年12月15日
 *      Author: Administrator
 */

#ifndef PROJECT_USER_APP_USER_MESH_USER_MESH_H_
#define PROJECT_USER_APP_USER_MESH_USER_MESH_H_

#include "includes.h"

#define MESH_ON_OFF_TYPE		1


extern uint8_t MeshSendBuf[64][16];
extern uint8_t DanHuoCtrl[4];

void clear_provision_ok(void);
uint8_t get_provision_ok(void);


void mesh_uart_send( uint8_t *dat,uint16_t len);
void mesh_uart_init(void);
void mesh_uart_process(void);
void ble_reset(void);

void mesh_thread_init(void);


////tx cmd///////////////////////////////////////
void start_wifi_config(void);
void stop_wifi_config(void);

/////mesh uart rx////////////////////////////////////////////
char get_wifi_info(uint8_t *dat, uint8_t dataLen);
char provision_data(uint8_t *dat, uint8_t len);

/////provision//////////////////////////////////////////////////////////////////
char provision_data_handle( uint8_t *dat, uint8_t len );
void provision_process(void);

////mesh node delete//////////////////////////////////////////////////////////////////////////
void mesh_delete_node_byAddr(uint16_t addr);
void mesh_delete_node_byStrDid(char *didstr);

#endif /* PROJECT_USER_APP_USER_MESH_USER_MESH_H_ */
