/*
 * node_list.c
 *
 *  Created on: 2022年12月30日
 *      Author: Administrator
 */
#include "user_flash.h"

uint8_t gucNodeNum = 0;

uint8_t node_number(void)
{
	return gucNodeNum ;
}

//byte 0: node id
//byte 1-2: address
//byte 3: model cnt
//byte 4: device type
//byte 5-10: pid (device mac address)
//byte 11: node heartbeat
u8 *pNodeList = NULL;

//
u16 get_element_addr(u8 *dID,u8 identifier)
{
	u16 i,addr = 0;
	for( i=0;i<128;i++ )
	{
		if( *(pNodeList+(i*12)) )
		{
			if( SearchSubStr( (pNodeList+(i*12)+5),6, dID,6) )
			{
				addr = *(pNodeList+(i*12)+1);
				addr <<= 8;
				addr |= *(pNodeList+(i*12)+2);
				if( identifier )
				{
					identifier--;
				}
				addr += identifier ;
				return addr ;
			}
		}else
		{
			break;
		}
	}
	return addr;
}

u16 get_element_addr_byReverDid(u8 *dID,u8 identifier)
{
	u16 addr = 0;
	u8 reverDid[8] = {0};

	reverDid[0] = *(dID+5);
	reverDid[1] = *(dID+4);
	reverDid[2] = *(dID+3);
	reverDid[3] = *(dID+2);
	reverDid[4] = *(dID+1);
	reverDid[5] = *(dID+0);
	addr = get_element_addr( reverDid,identifier );
	return addr;
}

u16 get_element_addr_byDidStr(char *dID)
{
	u8 DidHex[8] = {0},len;
	u16 addr = 0;

	AsciiStr2HexStr( (u8*)dID,12,DidHex,&len);
	addr = get_element_addr(DidHex,1);
	return addr;
}

u8 get_element_device_id(u16 ele, u8 *did )
{
	u8 eleCnt;
	u16 i,addr = 0;
	for( i=0;i<128;i++ )
	{
		if( *(pNodeList+(i*12)) )
		{
			addr = *(pNodeList+(i*12)+1);
			addr <<= 8;
			addr |= *(pNodeList+(i*12)+2);
			eleCnt = *(pNodeList+(i*12)+3);
			if( (addr<=ele)&&(ele<(addr+eleCnt)) )
			{
				memcpy(did,(pNodeList+(i*12)+5),6);
				return 1;
			}
		}else
		{
			break;
		}
	}
	return 0;
}

u8 get_element_didStr( u16 addr, char *didstr)
{
	u8 didhex[8] = {0};
	u8 ret=0;
	ret = get_element_device_id( addr,didhex );
	HexStr2AsciiStr( didhex,6, (u8*)didstr );
	return ret;
}

void get_node_info_byAddr(u16 addr, u8 *info )
{
	u8 eleCnt;
	u16 i,offsetAddr = 0;
	for( i=0;i<128;i++ )
	{
		if( *(pNodeList+(i*12)) )
		{
			offsetAddr = *(pNodeList+(i*12)+1);
			offsetAddr <<= 8;
			offsetAddr |= *(pNodeList+(i*12)+2);
			eleCnt = *(pNodeList+(i*12)+3);
			if( (offsetAddr<=addr)&&(addr<(offsetAddr+eleCnt)) )
			{
				*(info+0) = (u8)(offsetAddr>>8);
				*(info+1) = (u8)(offsetAddr>>0);
				*(info+2) = (addr-offsetAddr)+1 ;
				*(info+3) =  *(pNodeList+(i*12)+4);
				break;
			}
		}else
		{
			break;
		}
	}
}

void clearup_invalid_data(void)
{
	u16 i,b=0xFF;
	for( i=0;i<128;i++ )
	{
		if( *(pNodeList+(i*12)) )
		{
			if( b!=0xFF )
			{
				memcpy( (pNodeList+(b*12)), (pNodeList+(i*12)), 12);
				b++;
				memset( (pNodeList+(i*12)),0,12 );
			}
		}else
		{
			if( b==0xFF )
			{
				b = i;
			}
		}
	}
}

void delete_element_by_addr( u16 nodeAddr )
{
	u8 eleCnt;
	u16 i,addr = 0;
	for( i=0;i<128;i++ )
	{
		if( *(pNodeList+(i*12)) )
		{
			addr = *(pNodeList+(i*12)+1);
			addr <<= 8;
			addr |= *(pNodeList+(i*12)+2);
			eleCnt = *(pNodeList+(i*12)+3);
			if( (addr<=nodeAddr)&&(nodeAddr<(addr+eleCnt)) )
			{
				uint8_t nod[8] = "node0";
				NumberToStr( (*(pNodeList+(i*12))-1),&nod[4] );
				del_key( (char*)nod);
				memset( (pNodeList+(i*12)),0,12);
				clearup_invalid_data();
				break;
			}
		}else
		{
			break;
		}
	}
}

u16 get_element_base_addr( u16 nodeAddr )
{
	u8 eleCnt;
	u16 i,addr = 0;
	for( i=0;i<128;i++ )
	{
		if( *(pNodeList+(i*12)) )
		{
			addr = *(pNodeList+(i*12)+1);
			addr <<= 8;
			addr |= *(pNodeList+(i*12)+2);
			eleCnt = *(pNodeList+(i*12)+3);
			if( (addr<=nodeAddr)&&\
				(nodeAddr<(addr+eleCnt)) )
			{
				return addr;
			}
		}else
		{
			break;
		}
	}
	return nodeAddr ;
}

u8 get_pId_byAddr( u16 nodeAddr)
{
	u8 eleCnt;
	u16 i,addr = 0;
	for( i=0;i<128;i++ )
	{
		if( *(pNodeList+(i*12)) )
		{
			addr = *(pNodeList+(i*12)+1);
			addr <<= 8;
			addr |= *(pNodeList+(i*12)+2);
			eleCnt = *(pNodeList+(i*12)+3);
			if( (addr<=nodeAddr)&&\
				(nodeAddr<(addr+eleCnt)) )
			{
				return *(pNodeList+(i*12)+4);
			}
		}else
		{
			break;
		}
	}
	return 0 ;
}

void delete_element_by_devid( u8 *did )
{
	u16 i ;
	for( i=0;i<128;i++ )
	{
		if( *(pNodeList+(i*12)) )
		{
			if( SearchSubStr((pNodeList+(i*12)+5), 6, did, 6) )
			{
				uint8_t nod[8] = "node0";
				NumberToStr( (*(pNodeList+(i*12))-1),&nod[4] );
				del_key( (char*)nod);
				printf("delete node %s\n",nod);
				memset( (pNodeList+(i*12)),0,12);
				clearup_invalid_data();
				break;
			}
		}else
		{
			break;
		}
	}
}

void delete_all_node(void)
{
	u16 i,addr ;
	uint8_t nod[8] = "node0";
	for( i=0;i<128;i++ )
	{
		if( *(pNodeList+(i*12)) )
		{
			addr = *(pNodeList+(i*12)+1) ;
			addr <<= 8;
			addr |= *(pNodeList+(i*12)+2) ;
			mesh_delete_node_byAddr(addr);

			NumberToStr( (*(pNodeList+(i*12))-1),&nod[4] );
			del_key( (char*)nod);
		}else
		{
			break;
		}
	}
	memset(pNodeList,0,128*12);
}

u8 section(u16 start, u16 end, u16 dat)
{
	if( (start<=dat)&&(dat<=end) )
	{
		return 1;
	}
	return 0;
}

u16 get_usable_unicast_address(u16 uAddr, u8 eleCnt)
{
	u8 AddrInvalid = 0;
	u8 ModelCnt = 0;
	u16 i,j,addr = 0;
	u16 startAddr = 20,retry=500;

	startAddr = read_end_addr();
	if( uAddr>startAddr )
	{
		startAddr = uAddr ;
	}
	while( retry-- )
	{
		AddrInvalid = 0;
		for( i=0;i<128;i++ )
		{
			if( *(pNodeList+(i*12)) )
			{
				addr = *(pNodeList+(i*12)+1);
				addr <<= 8;
				addr |= *(pNodeList+(i*12)+2);
				ModelCnt = *(pNodeList+(i*12)+3);
				for( j=0;j<eleCnt;j++ )
				{
					if( section( addr,addr+(ModelCnt-1),(startAddr+j) ) )
					{
						AddrInvalid = 1;
						break;
					}
				}
				if( AddrInvalid )
				{
					break;
				}
			}else
			{
				break;
			}
		}
		if( AddrInvalid==0 )
		{
			write_end_addr( (startAddr+eleCnt) );
			return startAddr;
		}
		startAddr++;
	}
	write_end_addr( startAddr );
	return 0;
}

void save_node_info(u8 *info)
{
	u8 haveItem,si = 0xFF ;
	u8 nodeId[8] = "node0";
	u16 i,j,addr;

	gucNodeNum++;

	addr = *(info+0);
	addr <<= 8;
	addr |= *(info+1);

	for( i=0;i<128;i++ )
	{
		if( *(pNodeList+(i*12)) )
		{
			if( SearchSubStr( (pNodeList+(i*12)+5), 6, (info+4),6 ) )
			{
				memcpy( (pNodeList+(i*12)+1),info,10 );
				NumberToStr( i,&nodeId[4] );
				printf("%s->",nodeId);
				for(uint8_t k=0;k<11;k++ )
				{
					printf("%02x,",*(pNodeList+(i*12)+k));
				}
				printf("\n");
				if( write_key( (char*)nodeId,info,10)==0 )
				{
					write_key( (char*)nodeId,info,10) ;
				}
				return ;
			}
		}else
		{
			si  = i;
			break;
		}
	}
	for( i=0;i<128;i++ )
	{
		haveItem = 0;
		for( j=0;j<128;j++ )
		{
			if( *(pNodeList+(j*12)) )
			{
				if( *(pNodeList+(j*12))==(i+1) )
				{
					haveItem = 1;
					break;
				}
			}else
			{
				break;
			}
		}
		if( (haveItem==0)&&(si!=0xFF) )
		{
			NumberToStr( i,&nodeId[4] );
			*(pNodeList+(si*12)) = (i+1);
			memcpy( (pNodeList+(si*12)+1),info,10 );
			printf("%s->",nodeId);
			for(uint8_t k=0;k<11;k++ )
			{
				printf("%d,",*(pNodeList+(si*12)+k));
			}
			printf("\n");
			if( write_key( (char*)nodeId,info,10)==0 )
			{
				write_key( (char*)nodeId,info,10) ;
			}
			break; ;
		}
	}
}

uint8_t testaddr = 5;

void testsavenode(void)
{
	u8 info[12] = {0};

	info[0] = 0;
	info[1] = testaddr++;
	info[2] = 1;
	info[3] = 1;
	create_hex_random( &info[4],6 );
	save_node_info(info);
}

void clear_node_list(void)
{
	u8 i;
	u8 nodeId[8] = "node0";

	memset(pNodeList,0,12*128);
	for(i=0;i<128;i++)
	{
		nodeId[0] = 'n';
		nodeId[1] = 'o';
		nodeId[2] = 'd';
		nodeId[3] = 'e';
		NumberToStr( i,&nodeId[4] );
		del_key( (char *)nodeId );
	}
}

uint8_t get_node_cnt(void)
{
	uint8_t i,NodeCnt = 0;
	for( i=0;i<128;i++ )
	{
		if( *(pNodeList+(i*12)) )
		{
			NodeCnt++ ;
		}else
		{
			break;
		}
	}
	return NodeCnt;
}

void node_list_init(void)
{
	if( pNodeList==NULL )
	{
		pNodeList = (u8*)psram_malloc( 12*128 );
	}

	if( pNodeList!=NULL )
	{
		u8 i;
		u8 nodeId[8] = "node0";
		u16 saveIdx = 0;
		u8 len = 0;
		u16 addr = 0;
		printf("node list init...\n");
		memset(pNodeList,0,12*128);
		for(i=0;i<128;i++)
		{
			nodeId[0] = 'n';
			nodeId[1] = 'o';
			nodeId[2] = 'd';
			nodeId[3] = 'e';
			NumberToStr( i,&nodeId[4] );
			if( read_key((char *)nodeId,(pNodeList+saveIdx+1),&len) )
			{
				gucNodeNum++;
				*(pNodeList+saveIdx) = (i+1);
				printf("node :");
				for(char j=0;j<11;j++)
				{
					printf("%d,",*(pNodeList+saveIdx+j));
				}
				printf("\n");
				addr = *(pNodeList+saveIdx+1);
				addr <<= 8;
				addr |= *(pNodeList+saveIdx+2);
				post_device_online_status( addr, *(pNodeList+saveIdx+4),1);
				saveIdx+= 12 ;
			}
		}
	}
}

void all_device_operate(uint8_t operate_type,uint8_t onoff)
{
	uint8_t i,type ;
	uint8_t save[16] = {0};
	uint16_t addr;
	for( i=0;i<128;i++ )
	{
		save[0] = 1;
		save[3] = PUB_SET_MSG;
		if( *(pNodeList+(i*12)) )
		{
			type = *(pNodeList+(i*12)+4) ;
			if( operate_type==type )
			{
				save[7] = type ;
				if( type==DANHUO_SW1_TYPE )
				{
					save[0] = 2;
					save[4] = *(pNodeList+(i*12)+1) ;
					save[5] = *(pNodeList+(i*12)+2) ;
					save[6] = UNITE_CONTROL;
					if( onoff )
					{
						save[8] = 0x03;
					}else
					{
						save[8] = 0x02;
					}
					InsertData(MeshSendBuf,&save[0]);
				}else if( type==DANHUO_SW2_TYPE )
				{
					save[0] = 2;
					save[4] = *(pNodeList+(i*12)+1) ;
					save[5] = *(pNodeList+(i*12)+2) ;
					save[6] = UNITE_CONTROL;
					if( onoff )
					{
						save[8] = 0x0F;
					}else
					{
						save[8] = 0x0A;
					}
					InsertData(MeshSendBuf,&save[0]);
				}else if( type==DANHUO_SW3_TYPE )
				{
					save[0] = 2;
					save[4] = *(pNodeList+(i*12)+1) ;
					save[5] = *(pNodeList+(i*12)+2) ;
					save[6] = UNITE_CONTROL;
					if( onoff )
					{
						save[8] = 0x3F;
					}else
					{
						save[8] = 0x2A;
					}
					InsertData(MeshSendBuf,&save[0]);
				}else if( (type==DANHUO_SW1_TYPE)||(type==ONE_WAY_SWITCH_TYPE) )
				{
					save[4] = *(pNodeList+(i*12)+1) ;
					save[5] = *(pNodeList+(i*12)+2) ;
					save[6] = POWERSTATE ;
					save[7] = type ;
					save[8] = onoff ;
					save[14] = rand();
					InsertData(MeshSendBuf,save);
				}else if( type==ONE_WAY_SWITCH_TYPE )
				{
					addr = *(pNodeList+(i*12)+1) ;
					addr <<= 8;
					addr |= *(pNodeList+(i*12)+2) ;

					save[4] = (u8)(addr>>8);
					save[5] = (u8)(addr>>0);
					save[6] = POWERSTATE_1 ;
					save[7] = type ;
					save[8] = onoff ;
					save[14] = rand();
					InsertData(MeshSendBuf,save);

					addr++;
					save[4] = (u8)(addr>>8);
					save[5] = (u8)(addr>>0);
					save[6] = POWERSTATE_2 ;
					save[14] = rand();
					InsertData(MeshSendBuf,save);
				}else if( type==THREE_WAY_SWITCH_TYPE )
				{
					addr = *(pNodeList+(i*12)+1) ;
					addr <<= 8;
					addr |= *(pNodeList+(i*12)+2) ;

					save[4] = (u8)(addr>>8);
					save[5] = (u8)(addr>>0);
					save[6] = POWERSTATE_1 ;
					save[7] = type ;
					save[8] = onoff ;
					save[14] = rand();
					InsertData(MeshSendBuf,save);

					addr++;
					save[4] = (u8)(addr>>8);
					save[5] = (u8)(addr>>0);
					save[6] = POWERSTATE_2 ;
					save[14] = rand();
					InsertData(MeshSendBuf,save);

					addr++;
					save[4] = (u8)(addr>>8);
					save[5] = (u8)(addr>>0);
					save[6] = POWERSTATE_3 ;
					save[14] = rand();
					InsertData(MeshSendBuf,save);
				}else
				{
					save[4] = *(pNodeList+(i*12)+1) ;
					save[5] = *(pNodeList+(i*12)+2) ;
					save[6] = POWERSTATE ;
					save[7] = type ;
					save[8] = onoff ;
					save[14] = rand();
					InsertData(MeshSendBuf,save);
				}
			}
		}else
		{
			break;
		}
	}
	//relay_control( POWERSTATE_1,onoff);
	//relay_control( POWERSTATE_2,onoff);
}

void majhong_device_operate(uint8_t operate_type,uint8_t *info)
{
	uint8_t i,type ;
	uint8_t save[16] = {0};
	uint16_t addr;
	for( i=0;i<128;i++ )
	{
		save[0] = 1;
		save[3] = PUB_SET_MSG;
		if( *(pNodeList+(i*12)) )
		{
			type = *(pNodeList+(i*12)+4) ;
			if( operate_type==type )//
			{
				//save[7] = type ;
				//if( type==19 )
				save[4] = *(pNodeList+(i*12)+1) ;
				save[5] = *(pNodeList+(i*12)+2) ;
				save[6] = MAJIANG ;
				save[7] = type ;
				save[8] =  info[0] ;
				save[9] =  info[1] ;
				save[10] = info[2] ;
				save[11] = info[3] ;
				//save[14] = rand();
				InsertData(MeshSendBuf,save);
				
			}
		}else
		{
			break;
		}
	}
	//relay_control( POWERSTATE_1,onoff);
	//relay_control( POWERSTATE_2,onoff);
}


uint8_t gucPostDevicesOnlineIdx = 0;
uint16_t guiPostDevicesOnlineTime = 0;
void post_devices_online(void)
{
	if( pNodeList!=NULL )
	{
		uint16_t i,addr;
		for( i=0;i<128;i++ )
		{
			if( *(pNodeList+(i*12)) )
			{
				addr = *(pNodeList+(i*12)+1);
				addr <<= 8;
				addr |= *(pNodeList+(i*12)+2);
				post_device_online_status( addr,*(pNodeList+(i*12)+4),1);
			}else
			{
				break;
			}
		}

	}
	/*if( pNodeList!=NULL )
	{
		u16 i=0,addr = 0;
		gucPostDevicesOnlineIdx = 0;
		if( *(pNodeList+(i*12)) )
		{
			addr = *(pNodeList+(i*12)+1);
			addr <<= 8;
			addr |= *(pNodeList+(i*12)+2);
			post_device_online_status( addr,*(pNodeList+(i*12)+4),1);
			gucPostDevicesOnlineIdx++ ;
			guiPostDevicesOnlineTime = get_user_timetick();
		}
	}*/
}
/*
void post_next_devices_online(void)
{
	if( gucPostDevicesOnlineIdx )
	{
		u16 i=0,addr = 0;

		i = gucPostDevicesOnlineIdx;
		if( *(pNodeList+(i*12)) )
		{
			addr = *(pNodeList+(i*12)+1);
			addr <<= 8;
			addr |= *(pNodeList+(i*12)+2);
			if( post_device_online_status( addr,*(pNodeList+(i*12)+4),1) )
			{
				gucPostDevicesOnlineIdx++ ;
				guiPostDevicesOnlineTime = get_user_timetick();
				if( gucPostDevicesOnlineIdx>=128 )
				{
					gucPostDevicesOnlineIdx = 0;
				}
			}
		}else
		{
			gucPostDevicesOnlineIdx = 0;
		}
	}
}

void post_devices_process(void)
{
	if( gucPostDevicesOnlineIdx&&get_timetick_span(guiPostDevicesOnlineTime)>25)
	{
		post_next_devices_online();
	}
}
*/
uint16_t read_end_addr(void)
{
	uint8_t dat[8] = {0},len;
	uint16_t addr = 20 ;
	if( read_key( "endaddr",dat,&len ) )
	{
		addr = dat[0] ;
		addr <<= 8;
		addr |= dat[1] ;
		addr++;
	}
	return addr;
}

void write_end_addr( uint16_t addr)
{
	uint8_t dat[4] = {0};
	dat[0] = (uint8_t)(addr>>8);
	dat[1] = (uint8_t)(addr>>0);
	write_key( "endaddr",dat, 2 );
}

/////////list////////////////////////////////////////////////////////////////////////////////////////////////////////////

/////////address/////////////////////////////////////////////////////////////////////////////////////////////////////////


/////////device id/////////////////////////////////////////////////////////////////////////////////////////////////////////


/////////product id/////////////////////////////////////////////////////////////////////////////////////////////////////////
u8 get_pid_byaddr(u16 nodeAddr)
{
	u8 eleCnt;
	u16 i,addr = 0;
	for( i=0;i<128;i++ )
	{
		if( *(pNodeList+(i*12)) )
		{
			addr = *(pNodeList+(i*12)+1);
			addr <<= 8;
			addr |= *(pNodeList+(i*12)+2);
			eleCnt = *(pNodeList+(i*12)+3);
			if( (addr<=nodeAddr)&&\
				(nodeAddr<(addr+eleCnt)) )
			{
				return *(pNodeList+(i*12)+4);
			}
		}else
		{
			break;
		}
	}
	return 0;
}


/////////node heartbeat/////////////////////////////////////////////////////////////////////////////////////////////////////////
void update_node_heartbeat(u16 nodeAddr)
{
	u8 eleCnt;
	u16 i,addr = 0;
	for( i=0;i<128;i++ )
	{
		if( *(pNodeList+(i*12)) )
		{
			addr = *(pNodeList+(i*12)+1);
			addr <<= 8;
			addr |= *(pNodeList+(i*12)+2);
			eleCnt = *(pNodeList+(i*12)+3);
			
			if( (addr<=nodeAddr)&&(nodeAddr<(addr+eleCnt)) )
			{
				*(pNodeList+(i*12)+11) = 1;
			}
		}else
		{
			break;
		}
	}
}
uint16_t guiScanNodeHbTime = 0;
void node_heartbeat_process(void)
{
	if( get_timetick_span(guiScanNodeHbTime)>9000 )//3min
	{
		u16 i,addr = 0;
#if 0//jeff
		for( i=0;i<128;i++ )
		{
			if( *(pNodeList+(i*12)) )
			{
				if( *(pNodeList+(i*12)+11) == 1 )
				{
					//*(pNodeList+(i*12)+11) += 1;
					//if( *(pNodeList+(i*12)+11)>3 )
					{
						*(pNodeList+(i*12)+11) = 0;
						addr = *(pNodeList+(i*12)+1);
						addr <<= 8;
						addr |= *(pNodeList+(i*12)+2);
						post_device_online_status( addr,get_pid_byaddr(addr),1);
					}
				}
			}else
			{
				break;
			}
		}
#endif
		guiScanNodeHbTime = get_user_timetick();
	}
}





