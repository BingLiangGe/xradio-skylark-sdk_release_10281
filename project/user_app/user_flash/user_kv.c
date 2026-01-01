/*
 * user_kv.c
 *
 *  Created on: 2022年12月31日
 *      Author: Administrator
 */
#include "user_flash.h"

#define MFLASH 					0
//#define FLASH_ADDR				0x100000
//#define FLASH_BK_ADDR			(0x100000+0x1000)
//#define FLASH_ADDR				(PRJCONF_SYSINFO_ADDR + PRJCONF_SYSINFO_SIZE + 0x2000)
#define FLASH_ADDR				( PRJCONF_SYSINFO_ADDR + 0x2000 )
#define FLASH_BK_ADDR			(FLASH_ADDR+0x1000)
#define SECTION_SIZE			4096
#define FLASH_TOTAL_SIZE		4096

#define FLASH_LIST_ADDR			(FLASH_ADDR+0x2000)

volatile uint8_t gucFlashOprateFlag = 0;

//byte 0: flag, ff valid, non ff invalid
//byte 1: total data len
//byte 2: key name len
//byte 3: key data len

uint8_t *pSection = NULL;
void clear_up_flash_data(void)
{
	uint8_t itemLen=0,head = 0;
	uint16_t widx=0,ridx=0 ;

	while( ridx<(SECTION_SIZE-4) )
	{
		head = *(pSection+ridx);
		itemLen = *(pSection+ridx+1);
		if( itemLen==0xFF )//数据到头
		{
			memset( (pSection+widx),0xFF,(SECTION_SIZE-widx) );
			break;
		}else if( itemLen==0x00 )
		{
			ridx += 4;
		}else
		{
			if( head==0xFF )
			{
				if( widx!=ridx )
				{
					memcpy( (pSection+widx),(pSection+ridx),itemLen );
					memset( (pSection+ridx),0xFF,itemLen );
				}
				widx += itemLen ;
			}else
			{
				memset( (pSection+ridx),0xFF,itemLen );
			}
		}
		ridx += itemLen;
	}

	////erase backup section/////////////////////////////////////////////////////
	if (HAL_Flash_Erase(MFLASH, FLASH_ERASE_4KB, FLASH_ADDR, 1) != HAL_OK)
	{
		if( HAL_Flash_Erase(MFLASH, FLASH_ERASE_4KB, FLASH_ADDR, 1)!= HAL_OK )
		{
			return;
		}
	}
	if( widx )
	{
		if( HAL_Flash_Write(MFLASH, FLASH_ADDR, pSection, widx) != HAL_OK )
		{
			if( HAL_Flash_Write(MFLASH, FLASH_ADDR, pSection, widx) != HAL_OK )
			{
				printf("clear_up error\n");
			}
		}
	}
	printf("clear flash data...............\n");
}

u32 get_save_addr(void)
{
	u8 head=0,itemLen=0;
	u16 ridx = 0;

	while( ridx<(SECTION_SIZE-8) )
	{
		head = *(pSection+ridx);
		itemLen = *(pSection+ridx+1);
		if( head==0xFF )
		{
			if( itemLen==0xFF )
			{
				return ridx;
			}else if( itemLen==0 )
			{
				clear_up_flash_data();
				//ridx += 4;
				return 0xFFFF;
			}
		}else
		{
			if( (itemLen==0xFF)||(itemLen==0) )
			{
				clear_up_flash_data();
				return 0xFFFF;
			}
		}
		ridx += itemLen;
	}
	if( ridx>=(SECTION_SIZE-8))
	{
		clear_up_flash_data();
	}
	return 0xFFFF;
}

void _del_key(char *key)
{
	u8 head=0,itemLen=0,nameLen=0,keyLen;
	u32 ridx = 0;

	keyLen = strlen(key);
	while( ridx<(SECTION_SIZE-4) )
	{
		head = *(pSection+ridx);
		itemLen = *(pSection+ridx+1);
		nameLen = *(pSection+ridx+2);
		if( (itemLen==0xFF)||(itemLen==0) )
		{
			break;
		}
		if( (head==0xFF)&&(keyLen==nameLen) )
		{
			if( SearchSubStr( (pSection+ridx+4),keyLen,(u8*)key,keyLen) )
			{
				u8 header[4] = {0xAA,0,0,0};
				*(pSection+ridx) = 0xAA;
				if( HAL_Flash_Write(MFLASH, (ridx+FLASH_ADDR), header, 1) != HAL_OK )
				{
					HAL_Flash_Write(MFLASH, (ridx+FLASH_ADDR), header, 1);
				}
				return;
			}
		}
		ridx += itemLen;
	}
}

void del_key(char *key)
{
	uint8_t delay = 100 ;
	while( gucFlashOprateFlag )
	{
		OS_MSleep(100);
		delay--;
		if( delay==0 )return;
	}
	gucFlashOprateFlag = 1;
	if (HAL_Flash_Open(MFLASH, 2000) != HAL_OK)
	{
		printf("flash driver open failed\n");
		gucFlashOprateFlag = 0;
		return ;
	}

	_del_key(key);

	if (HAL_Flash_Close(MFLASH) != HAL_OK)
	{
		HAL_Flash_Close(MFLASH);
		printf("flash driver close failed\n");
	}
	gucFlashOprateFlag = 0;
}

//static OS_Mutex_t      kv_mutex;
//static uint8_t gucKvMutexInitFlag = 0;

//byte 0: flag, ff valid, non ff invalid
//byte 1: total data len
//byte 2: key name len
//byte 3: key data len

void del_all_data(void)
{
	u32 addr;

	uint8_t delay = 100 ;
	while( gucFlashOprateFlag )
	{
		OS_MSleep(100);
		delay--;
		if( delay==0 )break;
	}
	gucFlashOprateFlag = 1;
	if (HAL_Flash_Open(MFLASH, 2000) != HAL_OK)
	{
		printf("flash driver open failed\n");
		gucFlashOprateFlag = 0;
		return;
	}
	addr = FLASH_ADDR ;
	while( addr<(FLASH_ADDR+FLASH_TOTAL_SIZE) )
	{
		if (HAL_Flash_Erase(MFLASH, FLASH_ERASE_4KB, addr, 1) != HAL_OK)
		{
			if (HAL_Flash_Erase(MFLASH, FLASH_ERASE_4KB, addr, 1) != HAL_OK)
			{
				printf("dele data error...\n");
			}
		}
		addr += SECTION_SIZE ;
	}
	if (HAL_Flash_Close(MFLASH) != HAL_OK)
	{
		HAL_Flash_Close(MFLASH);
		printf("flash driver close failed\n");
	}
	gucFlashOprateFlag = 0;
}

char read_key( char *key,uint8_t *dat, uint8_t *dataLen )
{
	u8 head=0,itemLen=0,nameLen=0,keyLen;
	u32 ridx = 0;

	keyLen = strlen(key);
	while( ridx<(SECTION_SIZE-4) )
	{
		head = *(pSection+ridx);
		itemLen = *(pSection+ridx+1);
		nameLen = *(pSection+ridx+2);
		if( itemLen==0xFF )
		{
			break;
		}else if(itemLen==0)
		{
			ridx += 4;
		}else if( (head==0xFF)&&(keyLen==nameLen) )
		{
			if( SearchSubStr( (pSection+ridx+4),keyLen,(u8*)key,keyLen) )
			{
				*dataLen = *(pSection+ridx+3);
				memcpy(dat,(pSection+ridx+4+nameLen),(*dataLen) );
				return 1;
			}
		}
		ridx += itemLen;
	}
	return 0;
}

char write_key( char *key,uint8_t *dat, uint8_t dataLen )
{
	u8 keyNameLen=0,ret = 0,totalLen = 0;
	u8 keydata[128] = {0};
	u32 saveIdx;

	uint8_t delay = 100 ;
	while( gucFlashOprateFlag )
	{
		OS_MSleep(100);
		delay--;
		if( delay==0 )break;
	}
	gucFlashOprateFlag = 1;

	if (HAL_Flash_Open(MFLASH, 2000) != HAL_OK)
	{
		printf("flash driver open failed\n");
		gucFlashOprateFlag = 0;
		return ret;
	}
	_del_key(key);
	keyNameLen = strlen(key);
	saveIdx = get_save_addr();
	if( saveIdx==0xFFFF )
	{
		saveIdx = get_save_addr();
	}

	if( saveIdx!=0xFFFF )
	{
		keydata[0] = 0xFF ;
		totalLen = 4 + keyNameLen + dataLen ;
		if( totalLen%4 )
		{
			totalLen /= 4;
			totalLen *= 4;
			totalLen += 4;
		}
		keydata[1] = totalLen ;
		keydata[2] = keyNameLen ;
		keydata[3] = dataLen ;
		memcpy( &keydata[4],key,keyNameLen );
		memcpy( &keydata[4+keyNameLen],dat,dataLen );

		memcpy( (pSection+saveIdx),keydata,totalLen );
		//printf("save->%d:",(saveIdx+FLASH_ADDR));
		//for(uint8_t z=0;z<totalLen;z++ )
		//{
		//	printf("%02x ",keydata[z]);
		//}
		//printf("\n");
		if( HAL_Flash_Write(MFLASH, (saveIdx+FLASH_ADDR), keydata, totalLen) == HAL_OK )
		{
			ret = 1;
		}else if( HAL_Flash_Write(MFLASH, (saveIdx+FLASH_ADDR), keydata, totalLen) == HAL_OK )
		{
			ret = 1;
		}else
		{
			printf("write key fail......%d\n",(saveIdx+FLASH_ADDR));
		}
	}
	if (HAL_Flash_Close(MFLASH) != HAL_OK)
	{
		HAL_Flash_Close(MFLASH);
		printf("flash driver close failed\n");
	}
	gucFlashOprateFlag = 0;
	return ret;
}
/////////////////////////////////////////////////////////////////////////////////////
////////////////// 读多联多控数据
//key name 等于15byte，data第0byte是0xb3
/////////////////////////////////////////////////////////////////////////////////////
char read_union_data( uint8_t *dat, uint8_t buflen )
{
	u8 head=0,itemLen=0,nameLen=0,datlen;
	uint8_t saveIdx = 0;
	u32 ridx = 0;

	while( ridx<(SECTION_SIZE-4) )
	{
		head = *(pSection+ridx);
		itemLen = *(pSection+ridx+1);
		nameLen = *(pSection+ridx+2);
		datlen = *(pSection+ridx+3);
		if( (itemLen==0xFF)||(itemLen==0) )
		{
			break;
		}
		if( (head==0xFF)&&(nameLen==15) )
		{
			if( *(pSection+ridx+19)==0xb3 )
			{
				if( (saveIdx+datlen-1+4)>buflen )
				{
					return 1;
				}
				dat[saveIdx] = (datlen-1+4);saveIdx++;//pack len

				dat[saveIdx] = 0;saveIdx++;//time(0.1sunit)
				dat[saveIdx] = 0;saveIdx++;

				dat[saveIdx] = 0xff;saveIdx++;//on off status

				memcpy( (dat+saveIdx),(pSection+ridx+20),(datlen-1) );
				saveIdx += (datlen-1);
				printf("sync->");
				for( uint8_t z=0;z<(datlen-1);z++ )
				{
					printf("%02x ",*(pSection+ridx+20+z));
				}
				printf("\n");
			}
		}
		ridx += itemLen;
	}
	return 0;
}
char delete_union_data( void )
{
	u8 head=0,itemLen=0,nameLen=0,datlen;
	u32 ridx = 0;


	uint8_t delay = 100 ;
	while( gucFlashOprateFlag )
	{
		OS_MSleep(100);
		delay--;
		if( delay==0 )break;
	}
	gucFlashOprateFlag = 1;
	if (HAL_Flash_Open(MFLASH, 2000) != HAL_OK)
	{
		printf("flash driver open failed\n");
		gucFlashOprateFlag = 0;
		return 0;
	}

	while( ridx<(SECTION_SIZE-4) )
	{
		head = *(pSection+ridx);
		itemLen = *(pSection+ridx+1);
		nameLen = *(pSection+ridx+2);
		datlen = *(pSection+ridx+3);
		if( (itemLen==0xFF)||(itemLen==0) )
		{
			break;
		}
		if( (head==0xFF)&&(nameLen==15) )
		{
			if( *(pSection+ridx+19)==0xb3 )
			{
				uint8_t del = 0xAA ;
				*(pSection+ridx) = 0xAA;
				if( HAL_Flash_Write(MFLASH, (ridx+FLASH_ADDR), &del, 1) != HAL_OK )
				{
					HAL_Flash_Write(MFLASH, (ridx+FLASH_ADDR), &del, 1) ;
				}
			}
		}
		ridx += itemLen;
	}

	if (HAL_Flash_Close(MFLASH) != HAL_OK)
	{
		HAL_Flash_Close(MFLASH);
		printf("flash driver close failed\n");
	}
	gucFlashOprateFlag = 0;
	return 0;
}

char write_device_list(uint8_t *dat, uint16_t len)
{
	uint8_t delay = 100 ;
	while( gucFlashOprateFlag )
	{
		OS_MSleep(100);
		delay--;
		if( delay==0 )break;
	}
	gucFlashOprateFlag = 1;
	if (HAL_Flash_Open(MFLASH, 2000) != HAL_OK)
	{
		printf("flash driver open failed\n");
		gucFlashOprateFlag = 0;
		return 0;
	}

	if (HAL_Flash_Erase(MFLASH, FLASH_ERASE_4KB, FLASH_LIST_ADDR, 1) != HAL_OK)
	{
		if (HAL_Flash_Erase(MFLASH, FLASH_ERASE_4KB, FLASH_LIST_ADDR, 1) != HAL_OK)
		{
			printf("dele data error...\n");
		}
	}

	if( HAL_Flash_Write(MFLASH, FLASH_LIST_ADDR, dat, len) != HAL_OK )
	{
		HAL_Flash_Write(MFLASH, FLASH_LIST_ADDR, dat, len) ;
	}

	if (HAL_Flash_Close(MFLASH) != HAL_OK)
	{
		HAL_Flash_Close(MFLASH);
		printf("flash driver close failed\n");
	}
	gucFlashOprateFlag = 0;
	printf("save device list...\n");
	return 0;
}

char read_device_list(uint8_t *dat, uint16_t len)
{
	uint8_t delay = 100 ;
	while( gucFlashOprateFlag )
	{
		OS_MSleep(100);
		delay--;
		if( delay==0 )break;
	}
	gucFlashOprateFlag = 1;
	if (HAL_Flash_Open(MFLASH, 2000) != HAL_OK)
	{
		printf("flash driver open failed\n");
		gucFlashOprateFlag = 0;
		return 0;
	}
	if (HAL_Flash_Read(MFLASH, FLASH_LIST_ADDR, dat, len) != HAL_OK)
	{
		HAL_Flash_Read(MFLASH, FLASH_LIST_ADDR, dat, len);
	}

	if (HAL_Flash_Close(MFLASH) != HAL_OK)
	{
		HAL_Flash_Close(MFLASH);
		printf("flash driver close failed\n");
	}
	gucFlashOprateFlag = 0;
	printf("read device list...\n");
	return 0;
}


void user_kv_init(void)
{
	if( pSection==NULL )
	{
		pSection = (uint8_t*)psram_malloc(SECTION_SIZE);
		memset( pSection,0xFF,SECTION_SIZE );
	}
	uint8_t delay = 100 ;
	while( gucFlashOprateFlag )
	{
		OS_MSleep(100);
		delay--;
		if( delay==0 )break;
	}
	gucFlashOprateFlag = 1;
	if (HAL_Flash_Open(MFLASH, 2000) != HAL_OK)
	{
		printf("flash driver open failed\n");
		gucFlashOprateFlag = 0;
		return ;
	}
	if (HAL_Flash_Read(MFLASH, FLASH_ADDR, pSection, SECTION_SIZE) != HAL_OK)
	{
		if( HAL_Flash_Read(MFLASH, FLASH_ADDR, pSection, SECTION_SIZE)!= HAL_OK )
		{
			printf("read fail..\n");
		}
	}
	if (HAL_Flash_Close(MFLASH) != HAL_OK)
	{
		HAL_Flash_Close(MFLASH);
		printf("flash driver close failed\n");
	}
	gucFlashOprateFlag = 0;

	#if 0
	uint16_t cnt;
	for( cnt=0;cnt<4096;cnt++ )
	{
		printf("%02x",*(pSection+cnt));
		if( (cnt%500)==0 )
		{
			OS_MSleep(200);
		}
	}
	printf("\n");
	#endif
}



