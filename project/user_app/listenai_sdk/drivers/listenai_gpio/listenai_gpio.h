/*
 * listenai_gpio.h
 *
 *  Created on: 2023年2月1日
 *      Author: Administrator
 */

#ifndef PROJECT_USER_APP_LISTENAI_SDK_DRIVERS_LISTENAI_GPIO_LISTENAI_GPIO_H_
#define PROJECT_USER_APP_LISTENAI_SDK_DRIVERS_LISTENAI_GPIO_LISTENAI_GPIO_H_

#include "stdbool.h"
#include "includes.h"
#include "listenai_common.h"

void castor_gpio_init();
void castor_gpio_deinit();
// @ mode : 0 XR872使能CASTOR进入烧录状态; mode : 1 XR872使能CASTOR进入复位状态
void castor_burn(uint8_t mode);
void castor_power_ctrl(bool ctrl);
// @ XR872使能功放
void player_pa_en();
void player_pa_diable(void);

void gpio_pa23_ctrl(bool flag);



#endif /* PROJECT_USER_APP_LISTENAI_SDK_DRIVERS_LISTENAI_GPIO_LISTENAI_GPIO_H_ */
