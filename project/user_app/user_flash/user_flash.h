/*
 * user_flash.h
 *
 *  Created on: 2022年12月15日
 *      Author: Administrator
 */

#ifndef PROJECT_USER_APP_USER_FLASH_USER_FLASH_H_
#define PROJECT_USER_APP_USER_FLASH_USER_FLASH_H_

#include "includes.h"
#include "driver/chip/hal_flash.h"

extern volatile uint8_t gucFlashOprateFlag;
extern const char productId[35][12];

#define DEVICE_GATEWAY_TYPE				0
#define ONE_WAY_SWITCH_TYPE				1
#define TWO_WAY_SWITCH_TYPE				2
#define THREE_WAY_SWITCH_TYPE			3
#define CURTAIN_TYPE					4
#define LIGHT_STRIP_TPYE				5

#define DANHUO_SW1_TYPE					12
#define DANHUO_SW2_TYPE					13
#define DANHUO_SW3_TYPE					14


char* gataway_product_id(void);
char* gateway_mac_address(void);
char* gateway_secret(void);

void set_actual_userId(char *usrId);
char* get_actual_userId(void);



void get_net_key(uint8_t *netKey);

///////node list////////////////////////////////////////////////////////////////////////
u16 get_element_addr(u8 *dID,u8 identifier);
u16 get_element_addr_byReverDid(u8 *dID,u8 identifier);
u16 get_element_addr_byDidStr(char *dID);
u16 get_element_base_addr( u16 nodeAddr );

u8 get_element_device_id(u16 ele, u8 *did );
u8 get_element_didStr( u16 addr, char *didstr);

void get_node_info_byAddr(u16 addr, u8 *info );

void delete_element_by_addr( u16 nodeAddr );
void delete_element_by_devid( u8 *did );
void delete_all_node(void);

u16 get_usable_unicast_address(u16 uAddr, u8 eleCnt);
void save_node_info(u8 *info);
void clear_node_list(void);
void node_list_init(void);
uint8_t get_node_cnt(void);

//////user kv////////////////////////////////////////////////////////////////////////////////////////
void del_key(char *key);
void del_all_data(void);


char read_key( char *key,uint8_t *dat, uint8_t *dataLen );
char write_key( char *key,uint8_t *dat, uint8_t dataLen );

char read_union_data( uint8_t *dat, uint8_t buflen );
char delete_union_data( void );

////product id//////////////////////////////////////////////////////////////////////////////////////////////
u8 get_pId_byAddr( u16 nodeAddr);
void get_product_string(u8 productType, char *proIdStr);
u8 get_product_type( char *proIdStr );
u8 get_product_type_u32( u32 proId );
u8 get_node_element_cnt(u32 proId);

void post_devices_online(void);
//void post_next_devices_online(void);
//void post_devices_process(void);

uint16_t read_end_addr(void);
void write_end_addr( uint16_t addr);

void all_device_operate(uint8_t operate_type,uint8_t onoff);

char write_device_list(uint8_t *dat, uint16_t len);
char read_device_list(uint8_t *dat, uint16_t len);

void user_kv_init(void);
/////////list////////////////////////////////////////////////////////////////////////////////////////////////////////////

/////////address/////////////////////////////////////////////////////////////////////////////////////////////////////////


/////////device id/////////////////////////////////////////////////////////////////////////////////////////////////////////


/////////product id/////////////////////////////////////////////////////////////////////////////////////////////////////////
u8 get_pid_byaddr(u16 addr);

/////////node heartbeat/////////////////////////////////////////////////////////////////////////////////////////////////////////
void update_node_heartbeat(u16 nodeAddr);
void node_heartbeat_process(void);

#endif /* PROJECT_USER_APP_USER_FLASH_USER_FLASH_H_ */
























