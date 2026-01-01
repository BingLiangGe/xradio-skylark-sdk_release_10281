/*
 * mesh_model.c
 *
 *  Created on: 2023年1月6日
 *      Author: Administrator
 */

#include "user_mesh.h"

#define RETRY_CNT 	2
#define SENDING		1
#define SENDOK		0

uint8_t gucSigModelTid = 1;
uint8_t gucSigModelResendCnt = 0;
uint8_t gucSigModelSending = 0;
uint16_t guiSigModelSendTime = 0;
//byte 0: data len
//byte 1-n: datas
uint8_t SigDataBuf[48] = {0};

u8 sigmode_send_status(void)
{
	return gucSigModelSending ;
}

uint16_t guiPlayWelcomeTime = 0;
uint16_t guiPlayCloseTime = 0;
uint16_t guiDelayTimeToServer = 0;
uint16_t guiSocketCardFlag = 0;

static uint8_t insert_flag=0;
char sigmodel_response_handle( uint8_t *dat, uint8_t len )
{
	if( (*(dat+0)==0x91)&&(*(dat+1)==0xb5 ) )
	{
		if( gucSigModelSending==SENDING )
		{
			if( SearchSubStr( &SigDataBuf[1],SigDataBuf[0],(dat+len-4),2) )
			{
				if( DanHuoCtrl[0]==0 )
				{
					gucSigModelSending = SENDOK ;
				}
			}
		}
		return 1;
	}else if( (*(dat+0)==0x91)&&(*(dat+1)==0x81 ) )
	{
		u16 attr = 0;
		u16 addr = 0,offsetAddr=0;
		u32 opcode = 0;
		u8 save[16] = {0};

		//address
		addr = *(dat+3) ;
		addr <<= 8;
		addr |= *(dat+2) ;

		//opcode
		opcode = *(dat+6) ;
		opcode <<= 8 ;
		opcode |= *(dat+7) ;
		opcode <<= 8 ;
		opcode |= *(dat+8) ;
		//attribute
		attr = *(dat+11) ;
		attr <<= 8;
		attr |= *(dat+10) ;
		save[15] = 1;
		if( (opcode==SIG_VENDOR_OPCODE)||(opcode==SIG_VENDOR_OPCODE_ACK) )
		{

			save[0] = 1;
			SetPackTime(save);
			save[3] = PUB_POST_MSG;

			get_node_info_byAddr(addr, &save[4] );
			if( get_pId_byAddr(addr)==0 )
			{
				save[6] = 0;
			}else if( attr==ALI_ATTR_TYPE_ON_OFF )
			{
				clear_data_item( MeshSendBuf,PUB_SET_MSG,addr,MESH_SYNC_CONTROL);

				if( DanHuoCtrl[0] )
				{
					u16 danAddr;
					danAddr = DanHuoCtrl[1];danAddr<<=8;
					danAddr |= DanHuoCtrl[2];
					if(danAddr==addr)
					{
						DanHuoCtrl[0] = 0;
					}
				}

				sync_control_update( 0,addr,*(dat+12) );//sync control

				//printf("product type..............%d<<<\n",save[7]);
				if( (save[7]==TWO_WAY_SWITCH_TYPE)||(save[7]==THREE_WAY_SWITCH_TYPE)||\
					(save[7]==DANHUO_SW2_TYPE)||(save[7]==DANHUO_SW3_TYPE) )//switch
				{
					if( save[6]==1 )
					{
						save[6] = POWERSTATE_1 ;
					}else if( save[6]==2 )
					{
						save[6] = POWERSTATE_2 ;
					}else if( save[6]==3 )
					{
						save[6] = POWERSTATE_3 ;
					}
					uint16_t baseAddr = get_element_base_addr( addr );
					clear_data_item2( MeshSendBuf,PUB_SET_MSG,baseAddr,UNITE_CONTROL,3);
				}else
				{
					save[6] = POWERSTATE ;
				}

#if (GATEWAY_TYPE!=2 )
                if(save[6] != POWERSTATE)
                {
					if(get_scene_execute_status())
						goto post_exit;
                }
#endif

				
				save[8] = *(dat+12) ;
				offsetAddr = save[4];
				offsetAddr <<= 8;
				offsetAddr |= save[5];

				#if( GATEWAY_TYPE==3 )
					if((save[7]==11)&&save[8])
					{
						if( get_timetick_span(guiPlayWelcomeTime)>150 )
						{
						if(insert_flag == 0)
						{
						    set_insert_status(1);//open_all();
						#if (LOCAL_LOCK_GATEWAY == 1)
							gucLocalLockGateway=0;
							if( write_key( "LGW",&gucLocalLockGateway,1 )==0 )
							{
								write_key( "LGW",&gucLocalLockGateway,1 );
							}
						#endif
							user_soundplayer_play( TONE_ID_53 );
							guiPlayWelcomeTime = get_user_timetick();
							insert_flag=1;
                            guiSocketCardFlag = 1;

						}
						}
					}
				#elif( GATEWAY_TYPE==4 )
					if((save[7]==11)&&save[8])
					{
						if( get_timetick_span(guiPlayWelcomeTime)>150 )
						{
						if(insert_flag == 0)
						{
						    set_insert_status(1);//open_all();
						#if (LOCAL_LOCK_GATEWAY == 1)
							gucLocalLockGateway=0;
							if( write_key( "LGW",&gucLocalLockGateway,1 )==0 )
							{
								write_key( "LGW",&gucLocalLockGateway,1 );
							}
						#endif
							user_soundplayer_play( TONE_ID_54 );
							guiPlayWelcomeTime = get_user_timetick();
							insert_flag=1;
                            guiSocketCardFlag = 1;

						}
						}
					}
				#elif( GATEWAY_TYPE==5 )
					if((save[7]==11)&&save[8])
					{
						if( get_timetick_span(guiPlayWelcomeTime)>150 )
						{
						 if(insert_flag == 0)
						 {
						    set_insert_status(1);//open_all();
						#if (LOCAL_LOCK_GATEWAY == 1)
							gucLocalLockGateway=0;
							if( write_key( "LGW",&gucLocalLockGateway,1 )==0 )
							{
								write_key( "LGW",&gucLocalLockGateway,1 );
							}
						#endif
							user_soundplayer_play( TONE_ID_55 );
							guiPlayWelcomeTime = get_user_timetick();
							insert_flag=1;
                            guiSocketCardFlag = 1;

						 }
						}
					}
				#elif( GATEWAY_TYPE==6 )
					if((save[7]==11)&&save[8])
					{

						if( get_timetick_span(guiPlayWelcomeTime)>150 )
						{
						if(insert_flag == 0)
						{
							set_insert_status(1);//open_all();
						#if (LOCAL_LOCK_GATEWAY == 1)
						    gucLocalLockGateway=0;
							if( write_key( "LGW",&gucLocalLockGateway,1 )==0 )
							{
								write_key( "LGW",&gucLocalLockGateway,1 );
							}
						#endif
							user_soundplayer_play( TONE_ID_69 );
							guiPlayWelcomeTime = get_user_timetick();
							insert_flag=1;
                            guiSocketCardFlag = 1;
						}
						}
					}
				#elif( GATEWAY_TYPE==7 )
						if((save[7]==11)&&save[8])
						{
							if( get_timetick_span(guiPlayWelcomeTime)>150 )
							{
							if(insert_flag == 0)
							{
							    set_insert_status(1);//open_all();
							#if (LOCAL_LOCK_GATEWAY == 1)
								gucLocalLockGateway=0;
								if( write_key( "LGW",&gucLocalLockGateway,1 )==0 )
								{
									write_key( "LGW",&gucLocalLockGateway,1 );
								}
							#endif
								user_soundplayer_play( TONE_ID_70 );
								guiPlayWelcomeTime = get_user_timetick();
								insert_flag=1;
							}
							}
						}
				#elif( GATEWAY_TYPE==8 )
					if((save[7]==11)&&save[8])
					{

						if( get_timetick_span(guiPlayWelcomeTime)>150 )
						{
						if(insert_flag == 0)
						{
						    set_insert_status(1);//open_all();
						#if (LOCAL_LOCK_GATEWAY == 1)
						    gucLocalLockGateway=0;
							if( write_key( "LGW",&gucLocalLockGateway,1 )==0 )
							{
								write_key( "LGW",&gucLocalLockGateway,1 );
							}
						#endif
							user_soundplayer_play( TONE_ID_71 );
							guiPlayWelcomeTime = get_user_timetick();
							insert_flag=1;
                            guiSocketCardFlag = 1;
						}
						}
					}
				#elif( GATEWAY_TYPE==9 )
					if((save[7]==11)&&save[8])
					{

						if( get_timetick_span(guiPlayWelcomeTime)>150 )
						{
						if(insert_flag == 0)
						{
						    set_insert_status(1);//open_all();
						#if (LOCAL_LOCK_GATEWAY == 1)
						    gucLocalLockGateway=0;
							if( write_key( "LGW",&gucLocalLockGateway,1 )==0 )
							{
								write_key( "LGW",&gucLocalLockGateway,1 );
							}
						#endif
							user_soundplayer_play( TONE_ID_72 );
							guiPlayWelcomeTime = get_user_timetick();
							insert_flag=1;
                            guiSocketCardFlag = 1;
						}
						}
					}			
				#elif( GATEWAY_TYPE==10 )
					if((save[7]==11)&&save[8])
					{

						if( get_timetick_span(guiPlayWelcomeTime)>150 )
						{
						 if(insert_flag == 0)
						 {
						    set_insert_status(1);//open_all();
						#if (LOCAL_LOCK_GATEWAY == 1)
						    gucLocalLockGateway=0;
							if( write_key( "LGW",&gucLocalLockGateway,1 )==0 )
							{
								write_key( "LGW",&gucLocalLockGateway,1 );
							}
						#endif
							user_soundplayer_play( TONE_ID_74 );
							guiPlayWelcomeTime = get_user_timetick();
							insert_flag=1;
                            guiSocketCardFlag = 1;
						 }
						}
					}
				#elif( GATEWAY_TYPE==11 )
					if((save[7]==11)&&save[8])
					{
				
						if( get_timetick_span(guiPlayWelcomeTime)>150 )
						{
							if(insert_flag == 0)
							{
							   set_insert_status(1);//open_all();
							#if (LOCAL_LOCK_GATEWAY == 1)
								gucLocalLockGateway=0;
								if( write_key( "LGW",&gucLocalLockGateway,1 )==0 )
								{
									write_key( "LGW",&gucLocalLockGateway,1 );
								}
							#endif
								user_soundplayer_play( TONE_ID_75 );
								guiPlayWelcomeTime = get_user_timetick();
								insert_flag=1;
								guiSocketCardFlag = 1;
							}
						}
					}
				#elif( GATEWAY_TYPE==12 )
					if((save[7]==11)&&save[8])
					{
				
						if( get_timetick_span(guiPlayWelcomeTime)>150 )
						{
							if(insert_flag == 0)
							{
							   set_insert_status(1);//open_all();
							#if (LOCAL_LOCK_GATEWAY == 1)
								gucLocalLockGateway=0;
								if( write_key( "LGW",&gucLocalLockGateway,1 )==0 )
								{
									write_key( "LGW",&gucLocalLockGateway,1 );
								}
							#endif
								user_soundplayer_play( TONE_ID_76 );
								guiPlayWelcomeTime = get_user_timetick();
								insert_flag=1;
								guiSocketCardFlag = 1;
							}
						}
					}
			#elif( GATEWAY_TYPE==13 )
						if((save[7]==11)&&save[8])
						{
					
							if( get_timetick_span(guiPlayWelcomeTime)>150 )
							{
								if(insert_flag == 0)
								{
								   set_insert_status(1);//open_all();
								#if (LOCAL_LOCK_GATEWAY == 1)
									gucLocalLockGateway=0;
									if( write_key( "LGW",&gucLocalLockGateway,1 )==0 )
									{
										write_key( "LGW",&gucLocalLockGateway,1 );
									}
								#endif
									user_soundplayer_play( TONE_ID_77 );
									guiPlayWelcomeTime = get_user_timetick();
									insert_flag=1;
									guiSocketCardFlag = 1;
								}
							}
						}
					#elif( GATEWAY_TYPE==14 )
						if((save[7]==11)&&save[8])
						{
					
							if( get_timetick_span(guiPlayWelcomeTime)>150 )
							{
								if(insert_flag == 0)
								{
									set_insert_status(1);//open_all();
								#if (LOCAL_LOCK_GATEWAY == 1)
									gucLocalLockGateway=0;
									if( write_key( "LGW",&gucLocalLockGateway,1 )==0 )
									{
										write_key( "LGW",&gucLocalLockGateway,1 );
									}
								#endif
									user_soundplayer_play( TONE_ID_78 );
									guiPlayWelcomeTime = get_user_timetick();
									insert_flag=1;
									guiSocketCardFlag = 1;
								}
							}
						}
 					#elif( GATEWAY_TYPE==15 )
 					if((save[7]==11)&&save[8])
 					{
 				
 						if( get_timetick_span(guiPlayWelcomeTime)>150 )
 						{
 							if(insert_flag == 0)
 							{
 								set_insert_status(1);//open_all();
 							#if (LOCAL_LOCK_GATEWAY == 1)
 								gucLocalLockGateway=0;
 								if( write_key( "LGW",&gucLocalLockGateway,1 )==0 )
 								{
 									write_key( "LGW",&gucLocalLockGateway,1 );
 								}
 							#endif
 								user_soundplayer_play( TONE_ID_79 );
 								guiPlayWelcomeTime = get_user_timetick();								
 								insert_flag=1;
 								guiSocketCardFlag = 1;
 							}
 						}
 					}
 					#elif( GATEWAY_TYPE==16 )
 					if((save[7]==11)&&save[8])
 					{
 				
 						if( get_timetick_span(guiPlayWelcomeTime)>150 )
 						{
 							if(insert_flag == 0)
 							{
 								//open_all();
								set_insert_status(1);
 							#if (LOCAL_LOCK_GATEWAY == 1)
 								gucLocalLockGateway=0;
 								if( write_key( "LGW",&gucLocalLockGateway,1 )==0 )
 								{
 									write_key( "LGW",&gucLocalLockGateway,1 );
 								}
 							#endif
 								user_soundplayer_play( TONE_ID_80 );
 								guiPlayWelcomeTime = get_user_timetick(); 								
 								insert_flag=1;
 								guiSocketCardFlag = 1;
 							}
 						}
 					} 
					#elif( GATEWAY_TYPE==17 )
 					if((save[7]==11)&&save[8])
 					{
 				
 						if( get_timetick_span(guiPlayWelcomeTime)>150 )
 						{
 							if(insert_flag == 0)
 							{
 								set_insert_status(1);//open_all();
							#if (LOCAL_LOCK_GATEWAY == 1)
 								gucLocalLockGateway=0;
 								if( write_key( "LGW",&gucLocalLockGateway,1 )==0 )
 								{
 									write_key( "LGW",&gucLocalLockGateway,1 );
 								}
							#endif
 								user_soundplayer_play( TONE_ID_81 );
 								guiPlayWelcomeTime = get_user_timetick(); 								
 								insert_flag=1;
 								guiSocketCardFlag = 1;
 							}
 						}
 					} 

				#endif
				#if (( GATEWAY_TYPE!=1 )&&( GATEWAY_TYPE!=2 ))
				else
					{
						if((insert_flag == 1)&&((save[7]==11)&&(save[8] == 0)))
						{
							if( get_timetick_span(guiPlayCloseTime)>150 )
							{
							#if (LOCAL_LOCK_GATEWAY == 1)
								gucLocalLockGateway=1;
								if( write_key( "LGW",&gucLocalLockGateway,1 )==0 )
								{
									write_key( "LGW",&gucLocalLockGateway,1 );
								}
                            #endif
							    insert_flag=0;
								guiSocketCardFlag=2;
								//closed_all();
								set_insert_status(0);
								guiPlayCloseTime = get_user_timetick();
								//gucLocalLockGateway=1;
							}
						}
				   }
				#endif				
			}else if( attr==ATTR_CURTAIN_CONTROL )//开/关/停
			{
				save[6] = POWERSTATE ;
				save[8] = *(dat+12) ;
			}else if( attr==ATTR_CURTAIN_POSITION )
			{
				save[6] = CURTAINPOSITION ;
				save[8] = *(dat+12) ;
			}else if( attr==ATTR_LIGHT_HSV )
			{
				save[6] = HSVCOLOR ;
				memcpy(&save[8],(dat+12),4);
			}else if( attr==ATTR_LIGHT_TEMP )
			{
				uint16_t tempe = 0;
				save[6] = COLORTEMPERATURE ;
				tempe = *(dat+13) ;
				tempe <<= 8;
				tempe |= *(dat+12) ;
				if(tempe>800 )
				{
					tempe -= 800;
					tempe /= 192 ;
					save[8] = (u8)tempe ;
				}
			}else if( attr==ATTR_LIGHT_BRIGHTNESS )
			{
				uint16_t bri,tem = 0;
				if( len==18 )
				{
					save[6] = BRIGHT_TEMP ;
					bri = *(dat+13) ;
					bri <<= 8;
					bri |= *(dat+12) ;
					bri /= 655 ;

					tem = *(dat+17) ;
					tem <<= 8;
					tem |= *(dat+16) ;
					if(tem>800)
					{
						tem -= 800;
						tem /= 192;
					}else
					{
						tem = 0;
					}
					save[8] = (u8)bri ;
					save[10] = (u8)tem ;
				}else
				{
					save[6] = BRIGHTNESS ;
					bri = *(dat+13) ;
					bri <<= 8;
					bri |= *(dat+12) ;
					bri /= 655 ;
					save[8] = (u8)bri ;
				}
			}else if( attr==ATTR_DELETE_NOTE )
			{
				save[6] = 0 ;
				if( *(dat+12)==0x23 )
				{
					publish_event_delete_result( addr );
					//delete_element_by_addr( addr );
				}else if( *(dat+12)==0x03 )
				{
					post_device_online_status( addr,get_pid_byaddr(addr),1);
				}
			}else if(( attr==ATTR_NOTE_HEARTBEAT ) || ( attr==ATTR_NOTE_HEARTBEAT2 ))
			{
				update_node_heartbeat(addr);
			}else if( attr==ATTR_SECENE_AND_MODE )
			{
				uint16_t val = 0;
				val = *(dat+13); val <<= 8;
				val |= *(dat+12) ;

				if( val==1 )
				{
					save[6] = SECNE_TRIGGER_1 ;
				}else if( val==2 )
				{
					save[6] = SECNE_TRIGGER_2 ;
				}else if( val==3 )
				{
					save[6] = SECNE_TRIGGER_3 ;
				}

				save[8] = *(dat+12) ;
				save[9] = *(dat+13) ;
				save[10] = *(dat+9) ;
			}else if(attr==ATTR_MAJ_MSG)
			{
				save[6] = MAJIANG ;
				save[7] = 19;//34 ;
				save[8] = *(dat+12) ;
				printf("ATTR_MAJ_MSG type..............%d<<<\n",save[8]);
			}
			else
			{
				save[6] = 0 ;
			}
		}
		if( save[6] )
		{

			if(guiSocketCardFlag == 1)
			{				
				guiSocketCardFlag=0;
			}
			else if(guiSocketCardFlag == 2)
			{
			    guiSocketCardFlag=0;

			}

			InsertData(SendToServerDatas,save);
			addr = get_element_base_addr( addr );
			clear_data_item( MeshSendBuf,PUB_SET_MSG,addr,save[6]);

		}
		#if (GATEWAY_TYPE!=2 )
		post_exit:return 0;
		
		#endif
	}
	return 0;
}

void sigmodel_resend_process(void)
{
	if( gucSigModelSending==SENDING )
	{
		if( DanHuoCtrl[0] )
		{
			if( (DanHuoCtrl[1]==SigDataBuf[10])&&(DanHuoCtrl[2]==SigDataBuf[9]) )
			{
				if( get_timetick_span(guiSigModelSendTime)>5 )
				{
					mesh_uart_send( &SigDataBuf[1],SigDataBuf[0] );
					guiSigModelSendTime = get_user_timetick();
					DanHuoCtrl[0]--;
					if( DanHuoCtrl[0]==0 )
					{
						gucSigModelSending = SENDOK ;
					}
				}
				return ;
			}else
			{
				DanHuoCtrl[0] = 0;
				gucSigModelSending = SENDOK ;
			}
		}else if( get_timetick_span(guiSigModelSendTime)>10 )
		{
			if( ++gucSigModelResendCnt>3 )
			{
				gucSigModelSending = SENDOK ;
			}else
			{
				mesh_uart_send( &SigDataBuf[1],SigDataBuf[0] );
			}
			guiSigModelSendTime = get_user_timetick();
		}
	}
}

void send_sig_modle( u16 addr, u32 opcode, u8 *dat, u8 len)
{
	/*typedef struct{
	u16 nk_idx; //netkey index
	u16 ak_idx; //app_key index
	u8 retry_cnt; // 应用层 retry 的次数，未收到 rsp_max 个回复时应用层会 retry
	u8 rsp_max; // 表示期望收到的回复个数
	u16 adr_dst; // 目标地址
	u8 op; //操作码，op code 的第一个 byte
	u8 par[MESH_CMD_ACCESS_LEN_MAX]; //op code 的剩余 byte 以及 parameter
	}mesh_bulk_cmd_par_t;*/
	//Example: e8 ff 00 00 00 00 02 00 08 00 82 03 00 01
	u8 temp,packlen=0;

	SigDataBuf[1] = 0xe8;
	SigDataBuf[2] = 0xff;
	SigDataBuf[3] = 0x00;
	SigDataBuf[4] = 0x00;
	SigDataBuf[5] = 0x00;
	SigDataBuf[6] = 0x00;
	SigDataBuf[7] = RETRY_CNT;
	SigDataBuf[8] = 0x00;
	SigDataBuf[9] = (u8)(addr>>0) ;
	SigDataBuf[10] = (u8)(addr>>8) ;

	temp = (u8)(opcode>>16);
	if( temp&0x80 )//3 byte opcode
	{
		SigDataBuf[11] = (u8)(opcode>>16);
		SigDataBuf[12] = (u8)(opcode>>8);
		SigDataBuf[13] = (u8)(opcode>>0);
		memcpy( &SigDataBuf[14],dat,len );
		packlen = (13+len);
	}else
	{
		temp = (u8)(opcode>>8);
		if( temp&0x80 )// 2 byte opcode
		{
			SigDataBuf[11] = (u8)(opcode>>8);
			SigDataBuf[12] = (u8)(opcode>>0);
			memcpy( &SigDataBuf[13],dat,len );
			packlen = (12+len);
		}else	// 1 byte opcode
		{
			SigDataBuf[11] = (u8)(opcode>>0);
			memcpy( &SigDataBuf[12],dat,len );
			packlen = (11+len);
		}
	}
	SigDataBuf[0] = packlen;

	gucSigModelResendCnt = 0;
	gucSigModelSending = SENDING;
	guiSigModelSendTime = get_user_timetick();
	mesh_uart_send( &SigDataBuf[1],packlen );
}

void send_on_off_model(u16 addr, u8 state)
{
	u8 dat[4] = {0};
	dat[0] = state ;
	dat[1] = gucSigModelTid++;
	send_sig_modle( addr, SIG_ON_OFF_OPCODE, dat,2 );
}

void send_unite_onoff_model(u16 addr, u8 state)
{
	u8 dat[4] = {0};
	dat[0] = state ;
	dat[1] = gucSigModelTid++;
	send_sig_modle( addr, SIG_UNITE_ONOFF_OPCODE, dat,2 );
}

void send_curtain_model( u8 ctrlType, u16 addr, u16 val)
{
	u8 dat[8] = {0};

	dat[0] = 0;
	dat[1] = 1;
	dat[2] = gucSigModelTid++;
	if( ctrlType==CURTAIN_CONTROL )
	{
		dat[3] = 0x47;
		dat[4] = 0x05;
		dat[5] = (u8)val;
		send_sig_modle( addr, 0xD1A801, dat,6 );
	}else if( ctrlType==CURTAIN_POSITION )
	{
		dat[3] = 0x48;
		dat[4] = 0x05;
		dat[5] = (u8)val;
		send_sig_modle( addr, 0xD1A801, dat,6 );
	}else if(  ctrlType==CURTAIN_MODE )
	{
		dat[3] = 0x04;
		dat[4] = 0xf0;
		dat[5] = (u8)(val>>0);
		dat[6] = (u8)(val>>8);
		send_sig_modle( addr, 0xD1A801, dat,7 );
	}
}

void send_majhong_model( u16 addr, u8 var1, u8 var2, u8 var3,u8 var4)
{
	u8 dat[8] = {0};

	dat[0] = 0;
	dat[1] = 1;
	dat[2] = gucSigModelTid++;

	dat[3] = var1;
	dat[4] = var2;
	dat[5] = var3;
	dat[6] = var4;
	send_sig_modle( addr, 0xD1A801, dat,7 );

}


void send_color_temperature(u16 addr, u16 val)
{
	//temperature = 800+val*192;
	//38->e8 ff 00 00 00 00 02 00 04 00 82 65 a0 1f 00 00 09
	u8 dat[8] = {0};
	u16 temp = 0;
	temp = 800+(val*192);
	dat[0] = (u8)(temp>>0);
	dat[1] = (u8)(temp>>8);
	dat[4] = gucSigModelTid++;
	send_sig_modle( addr, 0x8265, dat,5 );
}
void send_light_brightness(u16 addr, u16 val)
{
	//brightness = val*655;
	//56->e8 ff 00 00 00 00 02 00 04 00 82 4d 48 8f 02
	u8 dat[4] = {0};
	u16 bri = 0;
	bri = 655*val;
	dat[0] = (u8)(bri>>0);
	dat[1] = (u8)(bri>>8);
	dat[2] = gucSigModelTid++;
	send_sig_modle( addr, 0x824d, dat,3 );
}

void send_light_hsv(u16 addr,u8 *hsv)
{
	//e8 ff 00 00 00 00 00 00 11 00 d1 a8 01 00 01 b0 e6 03 dd 00 56 64
	u8 dat[10] = {0};
	dat[0] = 0;
	dat[1] = 1;
	dat[2] = gucSigModelTid++;
	dat[3] = 0xe6;
	dat[4] = 0x03;
	dat[5] = *(hsv+0);//hue low
	dat[6] = *(hsv+1);//hue high
	dat[7] = *(hsv+2);//Saturation
	dat[8] = *(hsv+3);//Value
	send_sig_modle( addr, 0xd1a801, dat,9 );
}

void send_light_scene(u16 addr,u8 *scene)
{
	//e8 ff 00 00 00 00 02 00 11 00 82 5f 5f 7d e0 36 00 00 0b
	u8 dat[10] = {0};
	u16 val = 0;
	val = *(scene+1);
	val <<= 8;
	val |= *(scene+0);
	val *= 655 ;
	dat[0] = (u8)val;
	dat[1] = (u8)(val>>8);

	val = *(scene+3);
	val <<= 8;
	val |= *(scene+2);
	val *= 192;
	val += 800;
	dat[2] = (u8)val;
	dat[3] = (u8)(val>>8);
	dat[6] = gucSigModelTid++;
	send_sig_modle( addr, 0x825f, dat,7 );
}

void send_provision_finish( u16 addr )
{
	u8 dat[8] = {0};
	dat[0] = 0;
	dat[1] = 1;
	dat[2] = gucSigModelTid++;
	dat[3] = 0xe7;
	dat[4] = 0x03;
	dat[5] = 1;//hue low
	send_sig_modle( addr, 0xd1a801, dat,6 );
}




//e8 ff 00 00 fe ff 02 00 2d 00 80 49
void send_delete_node( u16 addr )
{
	u8 cmd[13] ={0xe8,0xff,0x00,0x00,0xfe,0xff,0x02,0x00,0x00,0x00,0x80,0x49};
	cmd[8] = (addr>>0);
	cmd[9] = (addr>>9);
	SigDataBuf[0] = 12;
	memcpy( &SigDataBuf[1],cmd,12 );
	gucSigModelResendCnt = 0;
	gucSigModelSending = SENDING;
	guiSigModelSendTime = get_user_timetick();
	mesh_uart_send( cmd,12);
}

void send_clear_mesh_node( void )
{
	//e9 ff 06
	u8 dat[4] = {0xe9,0xff,0x06};
	mesh_uart_send( dat,3 );
}

void send_gateway_reset(void)
{
	//e9 ff 02
	u8 dat[4] = {0xe9,0xff,0x02};
	mesh_uart_send( dat,3 );
}

void send_request_node_version( u16 addr )
{
	u8 dat[8] = {0};
	dat[0] = 0;
	dat[1] = 1;
	dat[2] = gucSigModelTid++;
	dat[3] = 0xe8;
	dat[4] = 0x03;
	dat[5] = 1;//hue low
	send_sig_modle( addr, 0xd0a801, dat,6 );
}

void send_wfl_mode(u16 addr,uint8_t *mod,uint8_t len)
{
	u8 dat[32] = {0};
	dat[0] = 0;
	dat[1] = 1;
	dat[2] = gucSigModelTid++;
	dat[3] = 0x28;
	dat[4] = 0x01;
	memcpy( &dat[5],mod,len );
	send_sig_modle( addr, 0xd1a801, dat,(5+len) );
}

void send_wfl_lenght(u16 addr,uint16_t  len)
{
	u8 dat[8] = {0};

	dat[0] = 0;
	dat[1] = 1;
	dat[2] = gucSigModelTid++;
	dat[3] = 0x29;
	dat[4] = 0x01;
	dat[5] = (u8)len;
	dat[6] = (u8)(len>>8);
	send_sig_modle( addr, 0xD1A801, dat,7 );
}




