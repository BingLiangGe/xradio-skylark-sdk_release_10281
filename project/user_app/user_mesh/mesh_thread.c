/*
 * mesh_thread.c
 *
 *  Created on: 2022年12月15日
 *      Author: Administrator
 */
#include "user_mesh.h"
#include "kernel/os/os.h"
#include "kernel/os/os_thread.h"
#include "sys/sys_heap.h"


//byte 0:次数，0和ff无效
//byte 1-2:时间，单位是0.1s
//byte 3:主题类型
//byte 4-5:id
//byte 6:identifier
//byte 7 :product type
//byte 8-15:value
uint8_t MeshSendBuf[BUF_ITEM][BUF_ITEM_LEN]={{0}} ;

uint8_t DanHuoCtrl[4] = {0};//0
//u8 gucNodeListInitFlag = 0;
u16 guiMeshSendTime = 0;
uint8_t gucFindMeshSendDataIdx=0;
void mesh_send_process(void)
{
	if( sigmode_send_status() )
	{
		sigmodel_resend_process();
	}else if( (get_timetick_span(guiMeshSendTime)>5)&&\
			FindCorretDataIndex( MeshSendBuf,BUF_ITEM, &gucFindMeshSendDataIdx) )
	{
		if( (MeshSendBuf[gucFindMeshSendDataIdx][0]>1)&&( GetPackTimeSpace(MeshSendBuf[gucFindMeshSendDataIdx])<50 ) )
		{
			gucFindMeshSendDataIdx++;
			return ;
		}
		MeshSendBuf[gucFindMeshSendDataIdx][0] += 1;
		SetPackTime( MeshSendBuf[gucFindMeshSendDataIdx] );
		if( MeshSendBuf[gucFindMeshSendDataIdx][0]>3 )
		{
			MeshSendBuf[gucFindMeshSendDataIdx][0] = 0xFF;
		}

		u16 addr = 0;
		addr = MeshSendBuf[gucFindMeshSendDataIdx][4] ;
		addr <<= 8 ;
		addr |= MeshSendBuf[gucFindMeshSendDataIdx][5] ;
		guiMeshSendTime = get_user_timetick();
		if( MeshSendBuf[gucFindMeshSendDataIdx][6]==HSVCOLOR )
		{
			send_light_hsv( addr,&MeshSendBuf[gucFindMeshSendDataIdx][8] );
		}else if( MeshSendBuf[gucFindMeshSendDataIdx][6]==WFLMODE )
		{
			send_wfl_mode( addr, get_Wfl_mode_data(MeshSendBuf[gucFindMeshSendDataIdx][8]), 20 );
			MeshSendBuf[gucFindMeshSendDataIdx][0] = 0xFF;
		}else if( MeshSendBuf[gucFindMeshSendDataIdx][6]==WFL_LENGHT )
		{
			uint16_t wfllenght = 0;
			wfllenght = MeshSendBuf[gucFindMeshSendDataIdx][9] ;
			wfllenght <<= 8;
			wfllenght |=  MeshSendBuf[gucFindMeshSendDataIdx][8] ;
			send_wfl_lenght( addr,wfllenght  );
			MeshSendBuf[gucFindMeshSendDataIdx][0] = 0xFF;
		}

		else if( (MeshSendBuf[gucFindMeshSendDataIdx][6]==POWERSTATE_1)||\
				  (MeshSendBuf[gucFindMeshSendDataIdx][6]==POWERSTATE_2)||\
				  (MeshSendBuf[gucFindMeshSendDataIdx][6]==POWERSTATE_3)||\
				  (MeshSendBuf[gucFindMeshSendDataIdx][6]==POWERSTATE) )
		{
			if( MeshSendBuf[gucFindMeshSendDataIdx][6]==POWERSTATE_2 )
			{
				addr += 1;
			}else if( MeshSendBuf[gucFindMeshSendDataIdx][6]==POWERSTATE_3 )
			{
				addr += 2;
			}
			if( (MeshSendBuf[gucFindMeshSendDataIdx][7]==CURTAIN)&&\
				(MeshSendBuf[gucFindMeshSendDataIdx][6]==POWERSTATE)	)
			{
				DanHuoCtrl[0] = 2 ;
				DanHuoCtrl[1] = (u8)(addr>>8);
				DanHuoCtrl[2] = (u8)(addr>>0);
				send_curtain_model( CURTAIN_CONTROL, addr,MeshSendBuf[gucFindMeshSendDataIdx][8]);
			}else
			{
				if( (MeshSendBuf[gucFindMeshSendDataIdx][7]==DANHUO_SW1_TYPE)||\
					(MeshSendBuf[gucFindMeshSendDataIdx][7]==DANHUO_SW2_TYPE)||\
					(MeshSendBuf[gucFindMeshSendDataIdx][7]==DANHUO_SW3_TYPE) )
				{
					DanHuoCtrl[0] = 6 ;
					DanHuoCtrl[1] = (u8)(addr>>8);
					DanHuoCtrl[2] = (u8)(addr>>0);
				}
				send_on_off_model( addr,MeshSendBuf[gucFindMeshSendDataIdx][8] );// on off switch
			}
		}else if( MeshSendBuf[gucFindMeshSendDataIdx][6]==UNITE_CONTROL )
		{
			if( (MeshSendBuf[gucFindMeshSendDataIdx][7]==DANHUO_SW1_TYPE)||\
				(MeshSendBuf[gucFindMeshSendDataIdx][7]==DANHUO_SW2_TYPE)||\
				(MeshSendBuf[gucFindMeshSendDataIdx][7]==DANHUO_SW3_TYPE) )
			{
				DanHuoCtrl[0] = 6 ;
				DanHuoCtrl[1] = (u8)(addr>>8);
				DanHuoCtrl[2] = (u8)(addr>>0);
			}
			send_unite_onoff_model(addr, MeshSendBuf[gucFindMeshSendDataIdx][8]);
		}else if( MeshSendBuf[gucFindMeshSendDataIdx][6]==MODE )
		{
			u16 mod;
			mod = MeshSendBuf[gucFindMeshSendDataIdx][9];
			mod <<= 8;
			mod |= MeshSendBuf[gucFindMeshSendDataIdx][8];
			if( MeshSendBuf[gucFindMeshSendDataIdx][7]==CURTAIN )
			{
				send_curtain_model( CURTAIN_MODE, addr,mod);
			}
			MeshSendBuf[gucFindMeshSendDataIdx][0] = 0;
		}else if( MeshSendBuf[gucFindMeshSendDataIdx][6]==CURTAINPOSITION )
		{
			DanHuoCtrl[0] = 2 ;
			DanHuoCtrl[1] = (u8)(addr>>8);
			DanHuoCtrl[2] = (u8)(addr>>0);
			send_curtain_model( CURTAIN_POSITION, addr,MeshSendBuf[gucFindMeshSendDataIdx][8]);
		}else if( MeshSendBuf[gucFindMeshSendDataIdx][6]==STOP )
		{
			if( MeshSendBuf[gucFindMeshSendDataIdx][7]==CURTAIN )
			{
				DanHuoCtrl[0] = 2 ;
				DanHuoCtrl[1] = (u8)(addr>>8);
				DanHuoCtrl[2] = (u8)(addr>>0);
				send_curtain_model( CURTAIN_CONTROL, addr,2);
			}
		}else if( MeshSendBuf[gucFindMeshSendDataIdx][6]==BRIGHT_TEMP )
		{
			send_light_scene( addr,&MeshSendBuf[gucFindMeshSendDataIdx][8] );
		}else if( MeshSendBuf[gucFindMeshSendDataIdx][6]==BRIGHTNESS )
		{
			send_light_brightness( addr,MeshSendBuf[gucFindMeshSendDataIdx][8] );
		}else if( MeshSendBuf[gucFindMeshSendDataIdx][6]==COLORTEMPERATURE )
		{
			send_color_temperature( addr,MeshSendBuf[gucFindMeshSendDataIdx][8] );
		}
		else if( MeshSendBuf[gucFindMeshSendDataIdx][6]==MAJIANG )
		{
			send_majhong_model( addr,MeshSendBuf[gucFindMeshSendDataIdx][8],MeshSendBuf[gucFindMeshSendDataIdx][9],MeshSendBuf[gucFindMeshSendDataIdx][10],MeshSendBuf[gucFindMeshSendDataIdx][11] );
		}
		else if( MeshSendBuf[gucFindMeshSendDataIdx][6]==WHOLEBEDLIFT )
		{

		}else if( MeshSendBuf[gucFindMeshSendDataIdx][6]==HEADCONTROL )
		{

		}else if( MeshSendBuf[gucFindMeshSendDataIdx][6]==FOOTCONTROL )
		{

		}else if( MeshSendBuf[gucFindMeshSendDataIdx][6]==PROVISION_OK )
		{
			//uint8_t rsponse[] ={0xe8, 0xff, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x13, 0x00, 0xd1, 0xa8, 0x01, 0x00, 0x01, 0xba, 0xe7, 0x03, 0x01};
			//rsponse[8] = MeshSendBuf[gucFindMeshSendDataIdx][5] ;
			//rsponse[9] = MeshSendBuf[gucFindMeshSendDataIdx][4] ;
			//mesh_uart_send( rsponse,sizeof(rsponse) );
			DanHuoCtrl[1] = (u8)(addr>>8);
			DanHuoCtrl[2] = (u8)(addr>>0);
			if( (MeshSendBuf[gucFindMeshSendDataIdx][7]==DANHUO_SW1_TYPE)||\
				(MeshSendBuf[gucFindMeshSendDataIdx][7]==DANHUO_SW2_TYPE)||\
				(MeshSendBuf[gucFindMeshSendDataIdx][7]==DANHUO_SW3_TYPE) )
			{
				DanHuoCtrl[0] = 6 ;
			}else
			{
				DanHuoCtrl[0] = 6 ;
			}
			send_provision_finish( addr );
		}else if( MeshSendBuf[gucFindMeshSendDataIdx][6]==MESH_DELETE )
		{
			uint8_t ptype =  get_pId_byAddr( addr );

			DanHuoCtrl[1] = (u8)(addr>>8);
			DanHuoCtrl[2] = (u8)(addr>>0);
			if( (MeshSendBuf[gucFindMeshSendDataIdx][7]==DANHUO_SW1_TYPE)||\
				(MeshSendBuf[gucFindMeshSendDataIdx][7]==DANHUO_SW2_TYPE)||\
				(MeshSendBuf[gucFindMeshSendDataIdx][7]==DANHUO_SW3_TYPE) )
			{
				DanHuoCtrl[0] = 6 ;
			}else
			{
				DanHuoCtrl[0] = 6 ;
			}
			//u8 cmd[13] ={0xe8,0xff,0x00,0x00,0xfe,0xff,0x02,0x00,0x00,0x00,0x80,0x49};
			//cmd[8] = MeshSendBuf[gucFindMeshSendDataIdx][5];
			//cmd[9] = MeshSendBuf[gucFindMeshSendDataIdx][4];
			//mesh_uart_send( cmd,12);
			send_delete_node( addr );

			MeshSendBuf[gucFindMeshSendDataIdx][0] = 0x00;
		}else if( MeshSendBuf[gucFindMeshSendDataIdx][6]==MESH_SYNC_CONTROL )
		{
			if( (MeshSendBuf[gucFindMeshSendDataIdx][7]==DANHUO_SW1_TYPE)||\
				(MeshSendBuf[gucFindMeshSendDataIdx][7]==DANHUO_SW2_TYPE)||\
				(MeshSendBuf[gucFindMeshSendDataIdx][7]==DANHUO_SW3_TYPE) )
			{
				DanHuoCtrl[0] = 6 ;
				DanHuoCtrl[1] = (u8)(addr>>8);
				DanHuoCtrl[2] = (u8)(addr>>0);
			}
			send_on_off_model( addr,MeshSendBuf[gucFindMeshSendDataIdx][8] );// on off switch
			//MeshSendBuf[gucFindMeshSendDataIdx][0] = 0;
		}
		gucFindMeshSendDataIdx++;
	}

}

void mesh_thread(void *arg)
{
	OS_MSleep(2000);
	mesh_uart_init();
	node_list_init();
	sync_control_init();
	app_key_creat();
	while(1)
	{
		mesh_send_process();
		mesh_uart_process();
		node_heartbeat_process();
		reset_mesh_process();
		OS_MSleep(20);
	}
}

static OS_Thread_t mesh_thread_handle;
void mesh_thread_init(void)
{
	//OS_ThreadCreate( &mesh_thread_handle,"mesh_thread",mesh_thread,NULL,3,6144 );
	OS_ThreadCreate( &mesh_thread_handle,"mesh_thread",mesh_thread,NULL,2,6144 );
}










