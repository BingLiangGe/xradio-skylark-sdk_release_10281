/*
 * mesh_provision.c
 *
 *  Created on: 2022年12月26日
 *      Author: Administrator
 */
#include "mesh_provision.h"
#include "FreeRTOS.h"
#include "queue.h"

#define MESH_RESET									1
#define MESH_GET_GW_INFO_STEP						2
#define MESH_START_PRIVISION_STEP					3
#define MESH_SHA256_DATA_STEP						4
#define MESH_SELECT_DEVICE_STEP						5
#define MESH_NETKEY_DATA_STEP						6
#define MESH_APPKEY_DATA_STEP						7
#define MESH_STOP_PRIVISION_STEP					8
#define MESH_SETPRO_INTERVAL						9

#define mesh_debug 1

const uint8_t app_key[] = {0x60,0x96,0x47,0x71,0x73,0x4f,0xbd,0x76,0xe3,0xb4,0x05,0x19,0xd1,0xd9,0x4a,0x48};
//uint8_t net_key[16] = {0};

uint8_t gucProvisionStep = 0;
//uint8_t gucProvisionDev = 0;


uint16_t gulProvisionAddr = 0;
uint32_t ProvisionDevice = 0;

uint8_t gucTxNetkyFlag = 0;
u16 guiGetBeaconTime = 0;

uint8_t gucGetNetKeyFlag = 0;

//byte 0-5:device reversal mac address
//byte 6-21:sha256 data
//uint8_t pShaData[24] = {0};

//byte 0:flag 1保存，2配过网。byte 1-6 mac
//byte 7:flag 1保存，2配过网。byte 8-13 mac
//byte 14:flag 1保存，2配过网。byte 15-20 mac
//byte 21:flag 1保存，2配过网。byte 22-27 mac
//byte 28:flag 1保存，2配过网。byte 29-34 mac
//byte 35:flag 1保存，2配过网。byte 36-41 mac
//byte 42-57 :net key
//byte 58-73 :sha256
uint8_t *pProData = NULL ;
uint16_t guiProvisionTime = 0;
uint32_t gulProvisionPid = 0;
u8 gucGetShaFlag = 0;
u8 gucProvisionIdx = 0;
uint16_t unicast_address = 0;

u8 bindMac[8] = {0};

void app_key_creat(void)
{
	int i=0;
	//return;
	char *gateway_mac=NULL;
	gateway_mac = gateway_mac_address();
	memcpy(app_key,gateway_mac,12);
	printf("\napp_key:");
	for(i=0; i< 16; i++)
		printf("%x,",app_key[i]);
	printf("\n");
}

void save_provision_mac(u8 *dat)
{
	for(u8 i=0;i<6;i++)
	{
		if( *(pProData+(i*7)) )
		{
			if( SearchSubStr( (pProData+(i*7)+1), 6, dat, 6) )
			{
				return ;
			}
		}else
		{
			*(pProData+(i*7)) = 1;
			memcpy( (pProData+(i*7)+1), dat, 6 );
			printf("save mac idx:%d.\n",i);
			break;
		}
	}
}

uint8_t gucSetTimespan = 0;
uint16_t guiEnterStepTime = 0;
void set_next_step_timespan(uint8_t span)
{
	gucSetTimespan = span ;
	guiEnterStepTime = get_user_timetick();
}
uint8_t enough_timespan(void)
{
	if( get_timetick_span(guiEnterStepTime)>gucSetTimespan )
	{
		return 1;
	}
	return 0;
}
u8 check_pro_data(u8 idx)
{
	if( *(pProData+(idx*7)) )
	{
		return 1;
	}
	return 0;
}

void insert_provision_ok( u16 addr )
{
	u8 save[16] = {0};
	save[0] = 1;
	SetPackTime(save);
	save[3] = PUB_SET_MSG ;
	save[4] = (u8)(addr>>8);
	save[5] = (u8)(addr>>0);
	save[6] = PROVISION_OK ;
	InsertData(MeshSendBuf,save);
}

void start_provision_device(char *deviceId )
{
	if( gulProvisionPid && get_timetick_span(guiProvisionTime)<1000)
	{
		return ;
	}
	guiProvisionTime = get_user_timetick();
	ble_reset();
	OS_MSleep(2500);
	gucProvisionStep = MESH_GET_GW_INFO_STEP;

	if( pProData==NULL )
	{
		pProData = (uint8_t *)malloc(80);
	}
	if( pProData!=NULL )
	{
		memset(pProData,0,80);
	}
	memset(bindMac,0,6);

	gucTxNetkyFlag = 0;
	gucGetNetKeyFlag = 0;

	gulProvisionPid = GetAsciiValue( deviceId );
	ProvisionDevice = gulProvisionPid;

	gucGetShaFlag = 0;
	gucProvisionIdx = 0;

	printf("provision id:%d\n",gulProvisionPid);
}

void tx_netkey_data(void)
{
	//len 44 byte
	//0:  e9 ff 0a
	//3:  1d 4a 3e cf bb a4 c2 77 f6 6b 79 86 1e 4d 0c 1b
	//19: 00 00 00 00 00 00 00
	//26: 11 00
	//28: 61 c8 77 58 ea db 8a f0 b1 23 d3 06 cf 0c 74 5e
	uint8_t cmd[48] = {0xe9,0xff,0x0a,0x00};
	u8 cnt;
	u16 unAddr;
	//get_net_key(&cmd[3]);
	memcpy( &cmd[3],(pProData+42),16);
	unAddr = get_element_addr_byReverDid( bindMac,1 );
	if( unAddr==0 )
	{
		cnt = get_node_element_cnt(gulProvisionPid);
		unAddr = get_usable_unicast_address( unicast_address,cnt);
	}
	gulProvisionAddr = unAddr ;
	cmd[26] = (u8)(unAddr>>0);
	cmd[27] = (u8)(unAddr>>8);
	memcpy( &cmd[28],(pProData+58),16);
	mesh_uart_send( cmd,28);
	//mesh_uart_send( cmd,44);
	//OS_MSleep(100);
	//mesh_uart_send( cmd,28);
}

void get_network_sha_data(u8 code,char *did,char *shaStr)
{
	if( code==0 )
	{
		u8 hexLen=0;
		u8 tembuf[32] = {0};

		if( did!=NULL )
		{
			AsciiStr2HexStr( did,strlen(did),bindMac,&hexLen );
		}
		AsciiStr2HexStr( (u8*)shaStr,32,tembuf,&hexLen);
		if( SearchSubStr(tembuf, hexLen, (pProData+58), hexLen)==0 )
		{
			memcpy((pProData+58),tembuf,hexLen);
			gucProvisionStep = MESH_SELECT_DEVICE_STEP;
		}
	}
}

char provision_data_handle( uint8_t *dat, uint8_t len )
{
	if( *(dat+0)==0x91 && *(dat+1)==0x8b )
	{
		if( gucGetNetKeyFlag==0 )
		{
			gucGetNetKeyFlag = 1;

			unicast_address = *(dat+27);
			unicast_address <<= 8;
			unicast_address |= *(dat+26);
			if( *(dat+2)==0x00 )
			{
				get_net_key( (pProData+42) );
				set_next_step_timespan(10);
				gucProvisionStep = MESH_SETPRO_INTERVAL;
			}else
			{
				memcpy( (pProData+42),(dat+3),16 );
				set_next_step_timespan(10);
				gucProvisionStep = MESH_START_PRIVISION_STEP;
			}
		}else
		{
			uint16_t newAddr = 0;
			newAddr = *(dat+27);
			newAddr <<= 8;
			newAddr |= *(dat+26);
			if( newAddr!=unicast_address )
			{
				set_next_step_timespan(10);
				gucProvisionStep = MESH_APPKEY_DATA_STEP;
			}
		}
		return 1;
	}else if( *(dat+0)==0x91 && *(dat+1)==0x88 )
	{
		guiGetBeaconTime = get_user_timetick();
		/*
		 * ex:91 88 2c  0 e0 f5 89 70 14 2b  0 a8  1 71 81 f0 ca  0 2c  0 e0 f5 89 70  2  0  0  0  0 bc  3  0 (without_uri)
		 * ex:91 88 5b  7 d0 f5 89 70 18 2b  0 a8  1 71 d8 7c 9a  0 5b  7 d0 f5 89 70  2  0  0  0  0 d9 74 78 b3 c1  5  0 (with uri)
		 * byte 0-1: header
		 * byte 2-7: mac
		 * byte 8: len
		 * byte 9: header.type, MESH_ADV_TYPE_BEACON 	(0x2B)
		 * byte 10: beacon_type,UNPROVISION_BEACON (0)
		 * 			typedef enum{
						UNPROVISION_BEACON = 0,
						SECURE_BEACON ,
						PRIVACY_BEACON,
						BEACON_TESTCASE=0x80,
						BEACON_RFU,
					}BEACON_ADV_TYPE;
		 *byte 11-26: device_uuid,product id is = (B[16]<<16)|(B[15]<<8)|(B[14])
		 *byte 27-28:oob_info
		 *byte 29-32: uri_hash (with uri. without uri without this line)
		 */
		if( *(dat+9)==0x2b && *(dat+10)==0x00 )
		{
			uint32_t productId = 0;
			productId = ((uint32_t)*(dat+17)<<24)|((uint32_t)*(dat+16)<<16)|((uint32_t)*(dat+15)<<8)|*(dat+14) ;
			if( productId==gulProvisionPid )
			{
				save_provision_mac( (dat+2) );

				if( gucProvisionIdx>5 )
				{

				}else if( check_pro_data(gucProvisionIdx) )
				{
					//gucGetShaFlag = 1;
					request_device_info( gucProvisionIdx,(pProData+(gucProvisionIdx*7)+1) );
					printf("request device info->%d\n",gucProvisionIdx);
					gucProvisionIdx++ ;
				}
			}
		}
		return 1;
	}else if( (*(dat+0)==0x91 && *(dat+1)==0x8d) )//provision ok
	{
		/*91 8d 05 00 01 ff d7 ed b1 3d 8a 6d b7 bb f6 51 bd cb 67 9c 99 18
		 * 即：91+8d+ VC_node_info_t。
			VC_node_info_t 定义如下：
			typedef struct{
			 u16 node_adr; // primary address
			 u8 element_cnt;
			 u8 rsv;
			 u8 dev_key[16];
			}VC_node_info_t;
		 */
		gulProvisionAddr = *(dat+3);
		gulProvisionAddr <<= 8;
		gulProvisionAddr |= *(dat+2);
		set_next_step_timespan(10);
		gucProvisionStep = MESH_APPKEY_DATA_STEP;

		return 1;
	}else if( *(dat+0)==0x91 && *(dat+1)==0x8a )//banding result
	{
		if( *(dat+2)==1 )
		{
			publish_add_result( 1,ProvisionDevice,bindMac );
			{
				u8 info[12] = {0};
				printf("info->%d,",ProvisionDevice);
				info[0] = (u8)(gulProvisionAddr>>8);
				info[1] = (u8)(gulProvisionAddr>>0);
				info[2] = get_node_element_cnt(ProvisionDevice);
				info[3] =  get_product_type_u32( ProvisionDevice );
				memcpy( &info[4],bindMac,6 );

				for(u8 j=0;j<10;j++)
				{
					printf("%2x,",info[j]);
				}
				printf("\n");
				save_node_info(info);
			}
			insert_provision_ok( gulProvisionAddr );
			set_next_step_timespan(10);
			gucProvisionStep = MESH_STOP_PRIVISION_STEP ;
		}else if( *(dat+2)==2 )
		{
			//insert_provision_ok( gulProvisionAddr );
			//gucProvisionStep = MESH_APPKEY_DATA_STEP ;
		}
	}else if( *(dat+0)==0x91 && *(dat+1)==0xb5 )//91 b5  1  0 15  0  0  0  0  0  0 60 96 47 71 73 4f bd 76 e3 b4  5 19 d1 d9 4a 48
	{
		if(len >=27 )
		{
			if( SearchSubStr(dat, len, (u8*)app_key, 16) )
			{
			    #if (mesh_debug == 1)
			    //printf("\n---------rive app key-------------\n");
				#endif
				gulProvisionAddr = *(dat+5) ;
				gulProvisionAddr <<= 8;
				gulProvisionAddr |= *(dat+4) ;
			}
		}
	}


	return 0;
}

//uint8_t queueMsg = 0;
void provision_process(void)
{
	if( gucProvisionStep&&enough_timespan() )
	{
		u8 step;
		step = gucProvisionStep ;
		gucProvisionStep = 0;

		if( step==MESH_NETKEY_DATA_STEP )
		{
			gucTxNetkyFlag = 1;
			guiGetBeaconTime = get_user_timetick();
		}else
		{
			gucTxNetkyFlag = 0;
		}

		switch( step )
		{
			case MESH_GET_GW_INFO_STEP: //获取网关配置信息
			{
				u8 cmd[4] = {0xe9,0xff,0x0c};
				mesh_uart_send( cmd,3);
				break;
			}

			case MESH_SETPRO_INTERVAL:
			{
				uint8_t procmd[30] = {0xe9,0xff,0x09};
				memcpy( &procmd[3],(pProData+42),16 );
				procmd[26] = 1;
				mesh_uart_send( procmd,28);
				OS_MSleep(80);
				mesh_uart_send( procmd,28);

				set_next_step_timespan(10);
				gucProvisionStep = MESH_START_PRIVISION_STEP;
				break;
			}

			case MESH_START_PRIVISION_STEP: //开始配网
			{
				uint8_t cmd[4] =  {0xe9,0xff,0x00,0x00};
				mesh_uart_send( cmd,3);
				clear_provision_ok();
				break;
			}

			case MESH_SELECT_DEVICE_STEP:
			{
				uint8_t cmd[12] =  {0xe9,0xff,0x08,0x00};
				//memcpy( &cmd[3],bindMac,6 );
				cmd[3] = bindMac[5];
				cmd[4] = bindMac[4];
				cmd[5] = bindMac[3];
				cmd[6] = bindMac[2];
				cmd[7] = bindMac[1];
				cmd[8] = bindMac[0];

				mesh_uart_send( cmd,9);
				OS_MSleep(80);
				mesh_uart_send( cmd,9);
				gucProvisionStep = MESH_SHA256_DATA_STEP;
				set_next_step_timespan(10);
				break;
			}

			case MESH_SHA256_DATA_STEP:
			{
				//e9 ff 87 9b 0f 5c 2d cc 2f 68 7f e2 63 13 76 d6 54 b4 ff
				uint8_t cmd[24] = {0xe9,0xff,0x87,0x00};
				memcpy( &cmd[3],(pProData+58),16);
				mesh_uart_send( cmd,19);
				//OS_MSleep(80);
				//mesh_uart_send( cmd,19);
				gucProvisionStep = MESH_NETKEY_DATA_STEP;
				set_next_step_timespan(10);
				break;
			}

			case MESH_NETKEY_DATA_STEP:
			{
				//get_net_key( (pProData+42) );
				tx_netkey_data();
				break;
			}

			case MESH_APPKEY_DATA_STEP:
			{
				uint8_t cmd[24]={0xe9, 0xff, 0x0b, 0x01, 0x00, 0x00 };
				memcpy(&cmd[6],app_key,16);
				mesh_uart_send( cmd,22);
				#if (mesh_debug == 1)
				///printf("\n---------send app key-------------\n");
				#endif
				break;
			}
			case MESH_STOP_PRIVISION_STEP:
			{
				uint8_t cmd[4] =  {0xe9,0xff,0x01,0x00};
				mesh_uart_send( cmd,3);
				gulProvisionPid = 0;
				break;
			}
			default:break;
		}
	}
	if( gulProvisionPid )
	{
		if( get_provision_ok() )
		{
			clear_provision_ok();
			set_next_step_timespan(10);
			gucProvisionStep = MESH_APPKEY_DATA_STEP;
		}

		if( get_timetick_span(guiProvisionTime)>3500 )
		{
			uint8_t cmd[4] =  {0xe9,0xff,0x01,0x00};
			mesh_uart_send( cmd,3);
			gulProvisionPid = 0;
			gucProvisionStep = 0;
		}

		if( gucTxNetkyFlag )
		{
			if( get_timetick_span(guiGetBeaconTime)>400 )
			{
				guiGetBeaconTime = get_user_timetick();

				uint8_t cmd[4]={0xe9, 0xff, 0x0c, 0x00 };
				mesh_uart_send( cmd,3);
			}
		}
	}
}










