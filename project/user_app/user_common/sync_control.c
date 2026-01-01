/*
 * sync_control.c
 *
 *  Created on: 2023年2月17日
 *      Author: Administrator
 */
#include "user_common.h"

//byte 0: data len,
//byte 1-2: time(0.1s unit)
//byte 3: on off status

#define SYNC_BUF_LEN	128
uint8_t sync_control_data[SYNC_BUF_LEN] = {0};

uint16_t uint8_to_uint16(uint8_t *d)
{
	uint16_t ret = 0;
	ret = *(d+0);
	ret <<= 8;
	ret |= *(d+1);
	return ret;
}

void sync_control_init(void)
{
	memset(sync_control_data,0,SYNC_BUF_LEN);
	read_union_data( sync_control_data,SYNC_BUF_LEN );
}

void sync_control_update(uint8 type,uint16_t addr,uint8_t onoff)
{
	uint8_t idx = 0,i;
	uint8_t pLen = 0,syncFlag ;
	uint8_t save[16] = {0};
	uint16_t syncAddr = 0;

	while( sync_control_data[idx] )
	{
		if( type||((GetPackTimeSpace(&sync_control_data[idx])>30) && (sync_control_data[idx+3]!=onoff)) )
		{
			pLen  = sync_control_data[idx] ;
			syncFlag = 0;
			for( i=4;i<pLen;i++ )
			{
				syncAddr = uint8_to_uint16( &sync_control_data[idx+i] ) ;
				i++;
				if( syncAddr==addr )
				{
					syncFlag = 1;
					break;
				}
			}
			if( syncFlag )
			{
				SetPackTime( &sync_control_data[idx] );
				sync_control_data[idx+3] = onoff;
				for( i=4;i<pLen;i++ )
				{
					syncAddr = uint8_to_uint16( &sync_control_data[idx+i] ) ;
					if( syncAddr!=addr )
					{
						if( syncAddr==1 )
						{
							relay_control( POWERSTATE_1,onoff );
						}else if( syncAddr==2 )
						{
							relay_control( POWERSTATE_2,onoff );
						}else if( syncAddr )
						{
							save[0] = 1;
							save[3] = PUB_SET_MSG;
							save[4] = (uint8_t)(syncAddr>>8);
							save[5] = (uint8_t)(syncAddr>>0);
							save[6] = MESH_SYNC_CONTROL ;
							save[7] = get_pId_byAddr(syncAddr) ;
							save[8] = onoff ;
							InsertData(MeshSendBuf,save);
							OS_MSleep(100);
						}
					}
					i++;
				}
			}
		}

		idx += sync_control_data[idx];
		if( idx>=SYNC_BUF_LEN )break;
	}
}








