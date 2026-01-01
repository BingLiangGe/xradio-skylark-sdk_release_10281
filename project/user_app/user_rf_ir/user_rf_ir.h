/*
 * user_rf.h
 *
 *  Created on: 2022年12月26日
 *      Author: Administrator
 */

#ifndef PROJECT_USER_APP_USER_RF_IR_USER_RF_IR_H_
#define PROJECT_USER_APP_USER_RF_IR_USER_RF_IR_H_

#include "includes.h"

enum signal_type_t
{
	IR_SIGNAL_TYPE = 1,
	RF_SIGNAL_TYPE = 2
};

typedef enum
{
	learn_all_off=0,
	rf_learn_on=1,
	ir_learn_on=2,
} learn_gpio_type_t;

typedef enum
{
  E201=1,
  E527=2,
  F201=3,
  E204=4,
  F203=5,
  MAX_TYPE,
}encodeType_t;

typedef struct {
	uint8_t data_type;
	uint8_t encode_type;
	uint8_t retry_cnt;
	uint16_t head_high_time;
	uint16_t head_low_time;
	uint16_t sym;
	uint16_t zero_time;
	uint8_t data_len;
	uint8_t data[10];
}rf_data_package_t;


void RF_SEND_HIGH(void);
void RF_SEND_LOW(void);
//#define RF_SEND_HIGH()	HAL_GPIO_WritePin( RF_SEND_PORT,RF_SEND_PIN,GPIO_PIN_HIGH);
//#define RF_SEND_LOW()	HAL_GPIO_WritePin( RF_SEND_PORT,RF_SEND_PIN,GPIO_PIN_LOW);

#define RF_RECEIVE_ENABLE_PORT	GPIO_PORT_A
#define RF_RECEIVE_ENABLE_PIN  	GPIO_PIN_8
#define RF_RECEIVE_ENABLE()		HAL_GPIO_WritePin( RF_RECEIVE_ENABLE_PORT,RF_RECEIVE_ENABLE_PIN,GPIO_PIN_LOW);
#define RF_RECEIVE_DISABLE()	HAL_GPIO_WritePin( RF_RECEIVE_ENABLE_PORT,RF_RECEIVE_ENABLE_PIN,GPIO_PIN_HIGH);

#define RF_RECEIVE_PORT			GPIO_PORT_A
#define RF_RECEIVE_PIN  		GPIO_PIN_9
#define RF_RECEIVE				HAL_GPIO_ReadPin(RF_RECEIVE_PORT,RF_RECEIVE_PIN)

extern uint8_t gucRfLearnEnable;
/////user_timer.c////////////////////////////////////////////////////////////////////////
void set_timer_period(uint32_t period);
void timer_init(void);
void save_signal_data(u8 signalType,u8 *dat, u8 len );
void save_lock_data(u8 signalType,u8 *dat, u8 len );
uint8_t stop_resend_lock(uint8_t *dat);

void signal_data_process(void);

void save_shading_data(u8 *dat, u8 len );//保存百叶窗上遮光下遮光数据
/////user_rf.c///////////////////////////////////////////////////////////////////////////////////
void user_rf_init(void);


/////user_rflearn.c//////////////////////////////////////////////////////////////////////////////////
void learn_gpio_control(learn_gpio_type_t type);
void rf_learn_start(void);
void start_provision_rfLock(void);
#endif /* PROJECT_USER_APP_USER_RF_IR_USER_RF_IR_H_ */
