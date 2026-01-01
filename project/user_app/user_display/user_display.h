/*
 * user_display.h
 *
 *  Created on: 2023年1月30日
 *      Author: Administrator
 */

#ifndef PROJECT_USER_APP_USER_DISPLAY_USER_DISPLAY_H_
#define PROJECT_USER_APP_USER_DISPLAY_USER_DISPLAY_H_

#include "includes.h"

#define air_cold_led 		0
#define air_hot_led 		1
#define air_arefaction_led 	2
#define wifi_led 			3

enum  {
	 lCD_OFF=0,
	 lCD_ON,
	 lCD_FLASH,
};

char display_init(void);
void display_number(uint8_t snum);
void turnoff_display(void);

void display_state_led(uint8_t led,uint8_t led_mode);

#endif /* PROJECT_USER_APP_USER_DISPLAY_USER_DISPLAY_H_ */
