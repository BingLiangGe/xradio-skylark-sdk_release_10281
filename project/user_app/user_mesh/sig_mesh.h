/*
 * sig_mesh.h
 *
 *  Created on: 2023年1月3日
 *      Author: Administrator
 */

#ifndef PROJECT_USER_APP_USER_MESH_SIG_MESH_H_
#define PROJECT_USER_APP_USER_MESH_SIG_MESH_H_
#include "includes.h"

//send opcode
#define SIG_ON_OFF_OPCODE			0x8203
#define SIG_UNITE_ONOFF_OPCODE		0x8207

//receive opcode
#define SIG_VENDOR_OPCODE			0xd3a801
#define SIG_VENDOR_OPCODE_ACK		0xd4a801

enum attr_type_t
{
	ALI_ATTR_TYPE_ON_OFF = 0x0100,
	ATTR_CURTAIN_CONTROL = 0x0547,
	ATTR_CURTAIN_POSITION = 0x0548,
	ATTR_SECENE_AND_MODE = 0xF004,
	ATTR_LIGHT_HSV = 0x03e6,
	ATTR_LIGHT_TEMP = 0x0122,
	ATTR_LIGHT_BRIGHTNESS = 0x0121,
	ATTR_DELETE_NOTE = 0xF009,
	ATTR_NOTE_HEARTBEAT = 0x03ea,
	ATTR_NOTE_HEARTBEAT2 = 0xea03,
	ATTR_MAJ_MSG = 0x0123,
};

enum curtain_control_type_t
{
	//CURTAIN_OPEN = 1,
	//CURTAIN_CLOSE,
	//CURTAIN_STOP,
	CURTAIN_CONTROL = 1,
	CURTAIN_POSITION,
	CURTAIN_MODE
};

u8 sigmode_send_status(void);
char sigmodel_response_handle( uint8_t *dat, uint8_t len );
void sigmodel_resend_process(void);
void send_on_off_model(u16 addr, u8 state);
void send_unite_onoff_model(u16 addr, u8 state);
////////////////////////////
void send_curtain_model( u8 ctrlType, u16 addr, u16 val);
void send_color_temperature(u16 addr, u16 val);
void send_light_brightness(u16 addr, u16 val);
void send_light_hsv(u16 addr,u8 *hsv);
void send_light_scene(u16 addr,u8 *scene);
void send_provision_finish( u16 addr );
void send_delete_node( u16 addr );
void send_wfl_mode(u16 addr,uint8_t *mod,uint8_t len);
void send_wfl_lenght(u16 addr,uint16_t  len);

void send_clear_mesh_node( void );

void send_gateway_reset(void);

#endif /* PROJECT_USER_APP_USER_MESH_SIG_MESH_H_ */










