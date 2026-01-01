/*
 * user_data_handle.c
 *
 *  Created on: 2022年12月15日
 *      Author: Administrator
 */

#include "user_data_handle.h"

#include "mbedtls/sha256.h"
#include "mbedtls/base64.h"
#include "stdlib.h"

void print_time(void)
{
	printf( "%d ms,",OS_TicksToMSecs(OS_GetTicks()) );
}

uint16_t SearchSubStr1(uint8_t *str1,uint16_t len1, uint8_t *str2, uint16_t len2)
{
    uint16_t str1Index,str2Index;
	uint16_t i=0;
	uint16_t rsmIndex=0;
	uint16_t rsmCnt=0;
    //printf("\n---------SearchSubStr1=%s----------\n",str1);
    for(str1Index=0;str1Index<len1;str1Index++)
    {
    	for(str2Index=rsmIndex;str2Index<len2;str2Index++)
    	{
    	   if(*(str1+str1Index)!=*(str2+str2Index))
    	   	{
    	   		continue;
    	   	}
		   else
		   	{
		   	    rsmIndex=str2Index;
				rsmCnt++;
		   		break;
		   	}
    	}
    }
    //printf("\n---------rsmCnt=%d----------\n",rsmCnt);
	if(rsmCnt>= len1)
	{
		return (str1Index+len2);
	}

	return 0;

#if 0	
    for(str1Index=0;str1Index<len1;str1Index++)
    {
        if(*(str1+str1Index)==*str2)
        {
           for(str2Index=0;str2Index<len2;str2Index++)
           {
	          if((str1Index+str2Index)>=len1)
	          {
	          	break;
	          }else if(*(str1+str1Index+str2Index)!=*(str2+str2Index))
              {
              	break;
              }
           }
           if(str2Index==len2)
           {
    			return (str1Index+len2);
           }
        }
		else
		{
			
		}
    }
#endif

    return 0;
}


uint16_t SearchSubStr(uint8_t *str1,uint16_t len1, uint8_t *str2, uint16_t len2)
{
    uint16_t str1Index,str2Index;
    for(str1Index=0;str1Index<len1;str1Index++)
    {
        if(*(str1+str1Index)==*str2)
        {
           for(str2Index=0;str2Index<len2;str2Index++)
           {
	          if((str1Index+str2Index)>=len1)
	          {
	          	break;
	          }else if(*(str1+str1Index+str2Index)!=*(str2+str2Index))
              {
              	break;
              }
           }
           if(str2Index==len2)
           {
    			return (str1Index+len2);
           }
        }
    }
    return 0;
}
char  Hex2Ascii(u8 hex)
{
	char ret = 0;
	hex &= 0x0F;
	if( hex<10 )
	{
		ret = hex+0x30;
	}else if(hex==10)
	{
		ret = 'a';
	}else if(hex==11)
	{
		ret = 'b';
	}else if(hex==12)
	{
		ret = 'c';
	}else if(hex==13)
	{
		ret = 'd';
	}else if(hex==14)
	{
		ret = 'e';
	}else if(hex==15)
	{
		ret = 'f';
	}
	return ret;
}
char Ascii2Hex(char Ascii)
{
	char ret = 0;
	if(Ascii>=0x30 && Ascii<0x3A)
	{
		ret = Ascii-0x30;
	}else if((Ascii=='a')||(Ascii=='A'))
	{
		ret = 10;
	}else if((Ascii=='b')||(Ascii=='B'))
	{
		ret = 11;
	}else if((Ascii=='c')||(Ascii=='C'))
	{
		ret = 12;
	}else if((Ascii=='d')||(Ascii=='D'))
	{
		ret = 13;
	}else if((Ascii=='e')||(Ascii=='E'))
	{
		ret = 14;
	}else if((Ascii=='f')||(Ascii=='F'))
	{
		ret = 15;
	}
	return ret;
}

uint32_t GetAsciiValue( char *snStr )
{
	uint32_t snNum = 0;
	uint8_t idStrLen = 0;

	idStrLen = strlen(snStr);
	while( idStrLen-- )
	{
		snNum *= 10;
		snNum += Ascii2Hex(*snStr);
		snStr++;
	}
	return snNum;
}
uint32_t GetAsciiHexValue( char *snStr )
{
	uint32_t snNum = 0;
	uint8_t idStrLen = 0;

	idStrLen = strlen(snStr);
	while( idStrLen-- )
	{
		snNum *= 16;
		snNum += Ascii2Hex(*snStr);
		snStr++;
	}
	return snNum;
}
void Hex2AsciiStr( char *AsciiStr,u8 hex )
{
	u8 idx = 0;
	if( hex&0xf0 )
	{
		*(AsciiStr+0) = Hex2Ascii(hex>>4);
		idx++;
	}
	*(AsciiStr+idx) = Hex2Ascii(hex&0x0f);
	idx++;
	*(AsciiStr+idx) = 0;
}
void  HexStr2AsciiStr(u8 *hexStr,u8 hexStrLen, u8 *AsciiStr)
{
	while( hexStrLen-- )
	{
		*AsciiStr = Hex2Ascii( (*hexStr)>>4 );
		AsciiStr++;
		*AsciiStr = Hex2Ascii( (*hexStr)&0x0F );
		AsciiStr++;
		hexStr++;
	}
	*AsciiStr = 0;
}
void AsciiStr2HexStr(u8 *AsciiStr,u8 asciiStrLen, u8 *HexStr,u8 *hexStrLen)
{
	u16 tempInex = 0;

	*hexStrLen = 0;
	while( asciiStrLen-- )
	{
		if( (tempInex%2)==0 )
		{
			*HexStr = Ascii2Hex( *AsciiStr );
			(*hexStrLen)++;
		}else
		{
			*HexStr <<= 4;
			*HexStr |= Ascii2Hex( *AsciiStr );
			HexStr++;
		}
		tempInex++;
		AsciiStr++;
	}
}

/////////////////////////////////////////////////////////////////
/*
const char num2char[17] = "0123456789abcdef";
void swapX(const uint8_t *src, uint8_t *dst, int len)
{
    int i;
    for (i = 0; i < len; i++)
        dst[len - 1 - i] = src[i];
}

void swap32(uint8_t dst[4], const uint8_t src[4])
{
    swapX(src, dst, 4);
}

void swap48(uint8_t dst[6], const uint8_t src[6])
{
    swapX(src, dst, 6);
}

void create_sha256_input_string(char *p_input,uint8_t *pid,uint8_t *p_mac,uint8_t *p_secret,uint32_t secret_len)
{
	uint8_t idx =0;
	uint8_t con_product_id_rev[4];
	swap32(con_product_id_rev,pid);

	uint8_t mac_address_sha256[6];
	swap48(mac_address_sha256,p_mac);


	for(int i=0;i<4;i++){
		p_input[idx++] = num2char [(con_product_id_rev[i]>>4) & 15];
		p_input[idx++] = num2char [con_product_id_rev[i] & 15];
	}
	p_input[idx++]=',';
	for(int i=0;i<6;i++){
		p_input[idx++] = num2char [(mac_address_sha256[i]>>4) & 15];
		p_input[idx++] = num2char [mac_address_sha256[i] & 15];
	}
	p_input[idx++]=',';
	memcpy(p_input + idx, p_secret, secret_len);
	idx += secret_len;
	p_input[idx++]='\0';
}
void caculate_sha256_pro_oob(uint8_t *auth_value,uint8_t *pid,uint8_t *p_mac,uint8_t *p_secret,uint32_t secret_len)
{
	char sha256_in[54];

	memset(sha256_in,0,sizeof(sha256_in));
	create_sha256_input_string(sha256_in,(uint8_t *)pid,p_mac,(uint8_t *)p_secret,secret_len);

	printf("sh256 in %s\n",sha256_in);
	uint8_t sha256_out[32];
	mbedtls_sha256((uint8_t *)sha256_in,strlen(sha256_in),sha256_out,0);

	//MESH_LOG_HEX(TAG,"sh256 out ",sha256_out,16);
	memcpy(auth_value, sha256_out, 16);
}
*/
/////////////////////////////////////////////////////////////////////////////////////////////////////
uint8 FindSaveableIndex(uint8 arr[][BUF_ITEM_LEN], uint8 len, uint8 *index )
{
	uint8 startIndex;
	uint8 bufLen = 0;

	uint16 tempTime,maxTime=0;

	startIndex = *index;
	bufLen = len;
	while(bufLen--)
	{
		if(startIndex>=len)startIndex = 0;
		if(arr[startIndex][0]==0)
		{
			*index = startIndex;
			return 1;
		}
		startIndex++;
	}
	for( startIndex=0; startIndex<len; startIndex++ )
	{
		if( arr[startIndex][0]==0xFF )
		{
			tempTime = arr[startIndex][1];
			tempTime <<=8 ;
			tempTime |= arr[startIndex][2];
			if( tempTime>maxTime )
			{
				maxTime = tempTime ;
				*index = startIndex ;
			}
		}
	}
	return 1;
}
uint8_t InsertData(uint8_t arr[][BUF_ITEM_LEN], uint8_t *datas)
{
	uint8_t i;

	if(*datas==0)return 0;
//	printf("ist->");
//	for(i=0;i<16;i++)
//	{
//		printf("%02x ",*(datas+i));
//	}
//	printf("\n");
	for(i=0; i<BUF_ITEM;i++)
	{
		if( SearchSubStr(&arr[i][3],4, (datas+3), 4) )
		{
			if( SearchSubStr(&arr[i][3],13, (datas+3), 13) )
			{
				if( GetPackTimeSpace(arr[i])<30 )
				{
					return 1;
				}
			}
			memcpy(arr[i],datas,BUF_ITEM_LEN);
			return 1;
		}
	}
	if(i>=BUF_ITEM)
	{
		uint8_t saveIndex = 0;
		FindSaveableIndex(arr, BUF_ITEM, &saveIndex );
		memcpy(arr[saveIndex],datas,BUF_ITEM_LEN);
		return 1;
	}
	return 0;
}

void clear_data_item( uint8_t arr[][BUF_ITEM_LEN],uint8_t type,uint16_t id,uint8_t cmd)
{
	uint8_t i,buf[8] = {0};
	buf[0] = type;
	buf[1] = (uint8_t)(id>>8);
	buf[2] = (uint8_t)id;
	buf[3] = cmd;

//	printf("clr->");
//	for( uint8_t j=0;j<4;j++ )
//	{
//		printf("%02x ",buf[j]);
//	}

	for(i=0; i<BUF_ITEM;i++)
	{
		if( SearchSubStr(&arr[i][3],4,buf, 4) )
		{
			arr[i][0] = 0xFF;
		}
	}
}
void clear_data_item2( uint8_t arr[][BUF_ITEM_LEN],uint8_t type,uint16_t id,uint8_t cmd,uint8_t headNum)
{
	uint8_t i,buf[8] = {0};
	buf[0] = type;
	buf[1] = (uint8_t)(id>>8);
	buf[2] = (uint8_t)id;
	buf[3] = cmd;

//	printf("clr->");
//	for( uint8_t j=0;j<4;j++ )
//	{
//		printf("%02x ",buf[j]);
//	}

	for(i=0; i<BUF_ITEM;i++)
	{
		if( SearchSubStr(&arr[i][3],4,buf, 4) )
		{
			if(arr[i][0]>=headNum)arr[i][0] = 0xFF;
		}
	}
}

uint8_t have_data_item( uint8_t arr[][BUF_ITEM_LEN] )
{
	uint8_t i;
	for(i=0; i<BUF_ITEM;i++)
	{
		if( (arr[i][0]!=0) && (arr[i][0]!=0xFF) )
		{
			return 1;
		}
	}
	return 0;
}

uint8_t FindCorretDataIndex(uint8_t arr[][BUF_ITEM_LEN], uint8_t len, uint8_t *index)
{
	uint8_t startIndex;
	uint8_t temLen =0;

	if( (*index)>=len )
	{
		*index = 0;
	}

	startIndex = *index;
	temLen = len ;
	while(temLen--)
	{
		if(startIndex>=len)startIndex = 0;
		if( arr[startIndex][0]==1 )
		{
			*index = startIndex;
			return 1;
		}
		startIndex++;
	}

	startIndex = *index;
	temLen = len ;
	while(temLen--)
	{
		if(startIndex>=len)startIndex = 0;
		if( (arr[startIndex][0]!=0) && (arr[startIndex][0]!=0xFF) )
		{
			*index = startIndex;
			return 1;
		}
		startIndex++;
	}
	return 0;
}

void SetPackTime(uint8 *pack)
{
	uint32 nowTime;

	nowTime = OS_TicksToMSecs(OS_GetTicks());
	nowTime /= 100; //0.1s
	*(pack+1) = (uint8_t)(nowTime>>8);
	*(pack+2) = (uint8_t)nowTime;
}
uint16 GetPackTimeSpace(uint8 *pack)
{
	uint16 time = 0,nowTime;
	time = *(pack+1);
	time <<= 8;
	time |= *(pack+2);
	nowTime = (uint16)( OS_TicksToMSecs(OS_GetTicks())/100 );
	if( nowTime>=time )
	{
		return (nowTime-time);
	}else
	{
		return (0xFFFF-time+nowTime);
	}
}

void create_random_string(char *str, uint8_t len)
{
	uint8_t i,ran;

	for( i=0;i<len;i++ )
	{
		ran = (uint8_t)rand();
		ran &= 0x0F;
		*(str+i) = Hex2Ascii(ran);
	}
}

void create_hex_random(uint8_t *hex, uint8_t len)
{
	uint8_t i;

	for( i=0;i<len;i++ )
	{
		*(hex+i) = (uint8_t)rand();
	}
}

void NumberToStr(u32 num,u8 *str)
{
	//uint32 tem=0;
	uint32 dev = 1000000000;
	uint8 head = 0;
	while(dev)
	{
		if(num/dev)
		{
			head = 1;
		}
		if( head )
		{
			if( dev==1000000000 )
			{
				*str = (uint8)((num/dev)+0x30);
			}else
			{
				*str = (uint8)( (( num%(dev*10) )/dev ) +0x30);
			}
			str++;
		}
		dev /= 10 ;
	}
	if(head==0)
	{
		*str = '0';
		str++;
	}
	*str = 0;
}

