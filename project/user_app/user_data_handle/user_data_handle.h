/*
 * user_data_handle.h
 *
 *  Created on: 2022年12月15日
 *      Author: Administrator
 */

#ifndef PROJECT_USER_APP_USER_DATA_HANDLE_USER_DATA_HANDLE_H_
#define PROJECT_USER_APP_USER_DATA_HANDLE_USER_DATA_HANDLE_H_

#include "includes.h"

void print_time(void);

uint16_t SearchSubStr(uint8_t *str1,uint16_t len1, uint8_t *str2, uint16_t len2);

uint32_t GetAsciiValue( char *snStr );
uint32_t GetAsciiHexValue( char *snStr );
void Hex2AsciiStr( char *AsciiStr,u8 hex );
void  HexStr2AsciiStr(u8 *hexStr,u8 hexStrLen, u8 *AsciiStr);
void AsciiStr2HexStr(u8 *AsciiStr,u8 asciiStrLen, u8 *HexStr,u8 *hexStrLen);

///////SHA 256///////////////////////////////////////////////////
//void caculate_sha256_pro_oob(uint8_t *auth_value,uint8_t *pid,uint8_t *p_mac,uint8_t *p_secret,uint32_t secret_len);

////////////////////////////////////////////////////////
uint8_t InsertData(uint8_t arr[][16], uint8_t *datas);
void clear_data_item( uint8_t arr[][16],uint8_t type,uint16_t id,uint8_t cmd);
void clear_data_item2( uint8_t arr[][16],uint8_t type,uint16_t id,uint8_t cmd,uint8_t headNum);
uint8_t have_data_item( uint8_t arr[][16] );
uint8_t FindCorretDataIndex(uint8_t arr[][16], uint8_t len, uint8_t *index);
////////////////////////////////////////////////////////////////////
void SetPackTime(uint8 *pack);
uint16 GetPackTimeSpace(uint8 *pack);

/////random////////////////////////////////////////////////////////
void create_random_string(char *str, uint8_t len);
void create_hex_random(uint8_t *hex, uint8_t len);

/////////////////////////////////////////////////////////////////////
void NumberToStr(u32 num,u8 *str);


#endif /* PROJECT_USER_APP_USER_DATA_HANDLE_USER_DATA_HANDLE_H_ */
