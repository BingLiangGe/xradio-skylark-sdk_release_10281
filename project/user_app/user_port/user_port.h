/*
 * user_port.h
 *
 *  Created on: 2022年12月14日
 *      Author: Administrator
 */

#ifndef PROJECT_USER_APP_USER_PORT_USER_PORT_H_
#define PROJECT_USER_APP_USER_PORT_USER_PORT_H_

#include "includes.h"
#include "driver/chip/hal_gpio.h"
#include "driver/chip/hal_wdg.h"

#define RELAY_ON	1
#define RELAY_OFF	0

typedef enum relay_def
{
	 RELAY1	=	0,
	 RELAY2	=	1
}relay_def_t;
////////relay////////////////////////////////////////////
uint8_t get_relay_status(uint8_t relay);
void relay_toogle(relay_def_t rel );


/////key///////////////////////////////////////////////
void user_touch_key_init(void);
void user_key_process(void);
void relay_control(u8 powerstate, u8 status);


/////user port///////////////////////////////////////////////////////////////////////
//void post_gateway_status_process(void);
void post_gateway_status(uint8_t ps );
void user_port_init(void);

#endif /* PROJECT_USER_APP_USER_PORT_USER_PORT_H_ */
