/*
 * properties_json.c
 *
 *  Created on: 2023年1月7日
 *      Author: Administrator
 */
#include "user_mqtt.h"

/*{
    "id": "123", //消息ID
    "time": 1524448722000, //时间
    "data": { //属性对象
        "productId":"56789",
        "deviceId":"123456",
        "properties":[{
            "identifier":"powerstate_1",
            "value":"0"
        },
        ...
        ]//属性键
    }
}*/


uint8_t gucPropertiesSetSn = 0;
uint8_t Wfl_Buf[6][20]={0};
uint8_t gucWflBufIdx = 0;

#if (GATEWAY_TYPE!=2 )
uint8_t sceneIdCnt=0;
u16     scene_data[25];
u16     sceneReplayCnt=0;
u16     temp_addr;

#endif

uint8_t *get_Wfl_mode_data(uint8_t idx)
{
	return Wfl_Buf[(idx%6)];
}


#if (GATEWAY_TYPE!=2 )
uint8_t query_scene_reply(u16 data)
{
	uint8_t ret=0;
	uint8_t index=0;

	for(index=0;index<sceneIdCnt;index++)
	{
		if(scene_data[index] == data)
		{
			//scene_data[index]=0;
			ret = 1;
			//printf("--------------no post[%d]=%x\n",sceneIdCnt,data);
			break;
		}
	}

	return ret;
}

void scene_execute_exit(void)
{
	
	if(sceneReplayCnt)
	{
		sceneReplayCnt--;
		if(sceneReplayCnt == 0)
		{
			memset(scene_data,0,25);
		}
	}
}

void set_scene_execute(void)
{	
	sceneReplayCnt = 800;
}

u16 get_scene_execute_status(void)
{	
	return sceneReplayCnt;
}

#endif

char parse_properties_json( u8 msgType, char *msg, u8 *dat)
{
	cJSON *msg_root = NULL;
	cJSON *data_json = NULL;

	cJSON *pIdJson = NULL;
	cJSON *dIdJson = NULL;
	cJSON *sIdJson = NULL;
	cJSON *properJson = NULL;
	cJSON *tempJson = NULL;
	int arrSize;
	msg_root= cJSON_Parse(msg);

	u8 ret = 0;
	if( msg_root == NULL )
	{
		return ret;
	}

	data_json = cJSON_GetObjectItem(msg_root,"data");
	if( data_json!=NULL )
	{
		//byte 0:次数，0和ff无效
		//byte 1-2:时间，单位是0.1s
		//byte 3:主题类型
		//byte 4-5:id
		//byte 6:identifier
		//byte 7 :product type
		//byte 8-15:value
		u8 save[16] = {0};

		u16 addr = 0;
		cJSON *identifier = NULL ;
		cJSON *val = NULL;

		save[0] = 1;
		//SetPackTime(save);
		save[3] = msgType;

		dIdJson = cJSON_GetObjectItem(data_json,"deviceId");
		if( dIdJson!=NULL )
		{
			addr = get_element_addr_byDidStr( dIdJson->valuestring );
			save[4] = (u8)(addr>>8);
			save[5] = (u8)(addr>>0);
		}


#if (GATEWAY_TYPE!=2 )				             
		sIdJson = cJSON_GetObjectItem(data_json,"isTrigger");
		if( sIdJson!=NULL )
		{
			if(sceneIdCnt >= 25)
				sceneIdCnt=0;
			sceneReplayCnt = 800;
			scene_data[sceneIdCnt++]=addr;

			//printf("-------------scene_data[%d]=%x\n",sceneIdCnt,addr);

		}
#endif
		
		pIdJson = cJSON_GetObjectItem(data_json,"productId");
		if( pIdJson!=NULL )
		{
			save[7] = get_product_type( pIdJson->valuestring );

			if(  (save[7]==DANHUO_SW1_TYPE)||(save[7]==DANHUO_SW2_TYPE)||(save[7]==DANHUO_SW3_TYPE) )
			{
				save[0] = 2;
			}
		}

		
		if( msgType==PUB_SET_MSG )
		{
			if( (strcmp( pIdJson->valuestring,"9337719")==0)||(strcmp( pIdJson->valuestring,"9337720")==0) )
			{
				u8 device[8] = {0},devLen=0,ck=0,z;
				u8 lockdat[22] = {
							0x77,
							0x01,
							26,//0x24,
							0x1, 0x5e,
							0x0d, 0xac,
							0x01, 0x5e,
							0x0d, 0xac,
							0x06, 0xAD, 0x00, 0x00, 0x00, 0x33, 0x00, 0x00, 0x00, 0x00, 0x00};
				AsciiStr2HexStr( (u8*)(dIdJson->valuestring),strlen(dIdJson->valuestring),device,&devLen );
				memcpy( &lockdat[13],&device[3],3);
				for(z=0;z<5;z++)
				{
					ck += lockdat[12+z];
				}
				lockdat[17] = ck;

				printf("lock->");
				for(z=0;z<22;z++)
				{
					printf("%02x ",lockdat[z]);
				}
				printf("\n");
				//save_signal_data( 0x77,lockdat,22 );
				save_lock_data(0x77,lockdat,22 );

				if( strcmp( pIdJson->valuestring,"9337720")==0 )
				{
					if( GATEWAY_TYPE==2 )
					{
						//user_soundplayer_play( TONE_ID_49 );
					}
				}

				cJSON_Delete(msg_root);


				return 0;
			}
		}
		properJson = cJSON_GetObjectItem(data_json,"properties");
		arrSize =cJSON_GetArraySize(properJson);
		for( u8 idx=0; idx<arrSize; idx++ )
		{
			tempJson = cJSON_GetArrayItem(properJson,idx) ;
			identifier = cJSON_GetObjectItem(tempJson,"identifier");

			if( strcmp( identifier->valuestring,"HSVColor" )==0 )//彩灯HSV
			{
				save[6] = HSVCOLOR;
				//"value": {"Hue": 360, "Value": 100, "Saturation": 100}
				val = cJSON_GetObjectItem(tempJson,"value");
				if( val!=NULL )
				{
					cJSON *hsv = NULL ;
					hsv = cJSON_GetObjectItem(val,"Hue");
					save[8] = (u8)((hsv->valueint)>>0) ;
					save[9] = (u8)((hsv->valueint)>>8) ;
					hsv = cJSON_GetObjectItem(val,"Saturation");
					save[10] = (u8)(hsv->valueint) ;
					hsv = cJSON_GetObjectItem(val,"Value");
					save[11] = (u8)(hsv->valueint) ;
				}
			}else
			{
				if( strcmp( identifier->valuestring,"wflmode" )==0 )//流水灯自定义模式
				{
					/*
					val = cJSON_GetObjectItem(tempJson,"value");//得到Json
					int array_1 =cJSON_GetArraySize(val);
					printf("JSON_GetArSize=%d",array_1);
					printf("\n");
					*/
					cJSON *arrayItem = NULL;
					cJSON *mid = NULL;
					cJSON *mtime = NULL;
					cJSON *wflArray = cJSON_GetObjectItem(tempJson,"value");
					int array_size =cJSON_GetArraySize(wflArray);
					if( array_size )
					{
						save[1] = 1;
						save[6] = WFLMODE;
						save[8] = gucWflBufIdx ;
						memset(Wfl_Buf[(gucWflBufIdx%6)],0,20);
						for(int i=0;i<array_size;i++)
						{
							arrayItem = cJSON_GetArrayItem(wflArray,i);
							mid =  cJSON_GetObjectItem(arrayItem,"modeId");
							mtime =  cJSON_GetObjectItem(arrayItem,"modetime");
							if( (mid!=NULL)&&(mtime!=NULL) )
							{
								Wfl_Buf[(gucWflBufIdx%6)][i*2] = mid->valueint;
								Wfl_Buf[(gucWflBufIdx%6)][(i*2)+1] = mtime->valueint;
							}
						}
						gucWflBufIdx++;
					}
				}else
				{
					uint32_t valdat = 0;
					val = cJSON_GetObjectItem(tempJson,"value");
					if( val->type== cJSON_String )
					{
						valdat = GetAsciiValue( val->valuestring );
					}else if( val->type== cJSON_Number )
					{
						valdat = val->valueint;
					}
					save[8] = (u8)(valdat>>0) ;
					save[9] = (u8)(valdat>>8) ;
				}

				if( strcmp( identifier->valuestring,"powerstate_1" )==0 )//1路开和关
				{
					save[6] = POWERSTATE_1;
					if(!save[7])save[5] = 1;
				}else if( strcmp( identifier->valuestring,"powerstate_2" )==0 )//2路开和关
				{
					save[6] = POWERSTATE_2;
					if(!save[7])save[5] = 2;
				}else if( strcmp( identifier->valuestring,"powerstate_3" )==0 )//3路开和关
				{
					save[6] = POWERSTATE_3;
					if(!save[7])save[5] = 3;
				}else if( strcmp( identifier->valuestring,"powerstate" )==0 )//开和关
				{
					save[6] = POWERSTATE;
				}else if( strcmp( identifier->valuestring,"mode" )==0 )//模式,窗帘和智能床，彩灯
				{
					save[6] = MODE;
				}else if( strcmp( identifier->valuestring,"curtainPosition" )==0 )//窗帘位置，0-100
				{
					save[6] = CURTAINPOSITION;
				}else if( strcmp( identifier->valuestring,"stop" )==0 )//窗帘停止
				{
					if( save[7]==CURTAIN )
					{
						save[6] = POWERSTATE;
						save[8] = 2;
					}else
					{
						save[6] = STOP;
					}
				}else if( strcmp( identifier->valuestring,"brightness" )==0 )//亮度
				{
					save[6] = BRIGHTNESS;
				}else if( strcmp( identifier->valuestring,"colorTemperature" )==0 )//色温
				{
					save[6] = COLORTEMPERATURE;
				}else if( strcmp( identifier->valuestring,"wholeBedLift" )==0 )//智能床 整床 上升、下降、停止
				{
					save[6] = WHOLEBEDLIFT;
				}else if( strcmp( identifier->valuestring,"headcontrol" )==0 )//智能床 头部控制 上升、下降、停止
				{
					save[6] = HEADCONTROL;
				}else if( strcmp( identifier->valuestring,"footControl" )==0 )//智能床 脚部控制 上升、下降、停止
				{
					save[6] = FOOTCONTROL;
				}else if( strcmp( identifier->valuestring,"scene1" )==0 )//智能床 脚部控制 上升、下降、停止
				{
					save[6] = SECNE_TRIGGER_1;
				}else if( strcmp( identifier->valuestring,"scene2" )==0 )//智能床 脚部控制 上升、下降、停止
				{
					save[6] = SECNE_TRIGGER_2;
				}else if( strcmp( identifier->valuestring,"scene3" )==0 )//智能床 脚部控制 上升、下降、停止
				{
					save[6] = SECNE_TRIGGER_3;
				}else if( strcmp( identifier->valuestring,"lampstriplength" )==0 )//智能床 脚部控制 上升、下降、停止
				{
					save[6] = WFL_LENGHT;
				}                   
				else if( strcmp( identifier->valuestring,"mahjongCode" )==0 )
				{
				    //uint32_t valdat = 0;
					save[6] = MAJIANG;

					cJSON *signaldata = cJSON_GetObjectItem(tempJson,"value");
					int array_size =cJSON_GetArraySize(signaldata);
					uint8_t buf[array_size] ;

					cJSON *arrItem =NULL;
					for(int i=0;i<array_size;i++)
					{
						arrItem = cJSON_GetArrayItem(signaldata,i);
						if( arrItem->type== cJSON_String )
						{
							//buf[i] = GetAsciiValue( arrItem->valuestring );
							buf[i] = GetAsciiHexValue( arrItem->valuestring );
						}else
						{
							buf[i] = (uint8_t)(arrItem->valueint);
						}
					}

					save[8] = buf[0] ;
					save[9] = buf[1];
					save[10] =buf[2];
					save[11] =buf[3];
				}

			}
			save[14] = gucPropertiesSetSn++;
			memcpy( (dat+(idx*16)), save ,16);
			//printf("parse->");
			//for(uint8_t k=0;k<16;k++)
			//{
			//	printf("%02x ",save[k]);
			//}
			//printf("\n");
			ret++;
		}

		if( arrSize==2 )
		{
			if( ( (*(dat+6)==BRIGHTNESS)||(*(dat+6)==COLORTEMPERATURE) )&&\
				( (*(dat+22)==BRIGHTNESS)||(*(dat+22)==COLORTEMPERATURE) ) )
			{
				if( *(dat+6)==BRIGHTNESS )
				{
					*(dat+10) = *(dat+24);
					*(dat+11) = *(dat+25);
				}else
				{
					*(dat+10) = *(dat+8);
					*(dat+11) = *(dat+9);
					*(dat+8) = *(dat+24);
					*(dat+9) = *(dat+25);
				}
				*(dat+6) = BRIGHT_TEMP ;
				*(dat+16) = 0;
			}
		}
	}
	cJSON_Delete(msg_root);
	return ret ;
}

char pub_properties_json( char *topic,char *SetId, u8 *info )
{
	cJSON *response_root = NULL;
	cJSON *dat = NULL;
	cJSON *iden = NULL;
	cJSON *val = NULL;
	char ret = 0;
	char str[16] = {0};
	char pro_id[16] = {0};

	response_root = cJSON_CreateObject();
	//id
	create_random_string( SetId,32 );
	cJSON_AddStringToObject( response_root,"id",SetId );
	//code
	cJSON_AddNumberToObject(response_root,"code",0);

	dat = cJSON_CreateObject();
	//pro id
	get_product_string( *(info+7),str );
	cJSON_AddStringToObject( dat,"productId",str );
	memcpy(pro_id,str,sizeof(str));
	//device id
	if( *(info+7)==0 )
	{
		cJSON_AddStringToObject( dat,"deviceId",gateway_mac_address() );
	}else
	{
		u16 addr;
		addr = *(info+4);
		addr <<= 8;
		addr |= *(info+5);
		#if (GATEWAY_TYPE!=2 )
		temp_addr = addr;
		#endif
		get_element_didStr( addr,str );
		cJSON_AddStringToObject( dat,"deviceId",str );
	}

#if (GATEWAY_TYPE!=2 )
	if(strcmp("10724821",pro_id))//if( *(info+6)!=POWERSTATE ) 
	{
		if(query_scene_reply(temp_addr) || (sceneReplayCnt > 0))
		{
			cJSON_Delete(response_root);
			return 0;
		}
	}
#endif

	
	if( *(info+15) )
	{
		cJSON_AddStringToObject( dat,"type","2" );
	}
	cJSON *pro_json = cJSON_CreateArray();

	val = cJSON_CreateObject();
	if(*(info+6)<HSVCOLOR)
	{
		cJSON_Delete(response_root);
		return 0;
	}else if( *(info+6)==HSVCOLOR )
	{
		u16 hue = 0;
		iden = cJSON_CreateObject();
		cJSON_AddStringToObject( iden,"identifier","HSVColor" );
		hue = *(info+9) ;
		hue <<= 8;
		hue |= *(info+8) ;
		NumberToStr(hue,(u8*)str);
		cJSON_AddStringToObject( val,"Hue",str );

		NumberToStr(*(info+10),(u8*)str);
		cJSON_AddStringToObject( val,"Saturation",str );

		NumberToStr(*(info+11),(u8*)str);
		cJSON_AddStringToObject( val,"Value",str );

		cJSON_AddItemToObject( iden,"value",val );

		cJSON_AddItemToArray( pro_json,iden );

	}else if( *(info+6)==WFLMODE )
	{
		iden = cJSON_CreateObject();
		cJSON_AddStringToObject( iden,"identifier","wflmode" );

		cJSON *value_json=cJSON_CreateArray();
		uint8_t vIdx = 0;
		vIdx = *(info+8);

		for(uint8_t k=0;k<10;k++)
		{
			if( Wfl_Buf[vIdx%6][(k*2)] )
			{
				cJSON *vItem = cJSON_CreateObject();
				cJSON_AddNumberToObject(vItem,"modeId",Wfl_Buf[vIdx%6][(k*2)]);
				cJSON_AddNumberToObject(vItem,"modetime",Wfl_Buf[vIdx%6][(k*2)+1]);
				cJSON_AddItemToArray(value_json,vItem);
			}else
			{
				break;
			}
		}
		cJSON_AddItemToObject(iden,"value",value_json);
		cJSON_AddItemToArray( pro_json,iden );
	}else if( *(info+6)==BRIGHT_TEMP )
	{
		cJSON *item1 = cJSON_CreateObject();
		uint8_t numBuf[8]={0};
		uint16_t temVal = 0;

		cJSON_AddStringToObject( item1,"identifier","brightness" );
		temVal = ((u16)(*(info+9))<<8)|*(info+8);
		NumberToStr( temVal,numBuf);
		cJSON_AddStringToObject( item1,"value",(char*)numBuf );

		cJSON *item2 = cJSON_CreateObject();
		cJSON_AddStringToObject( item2,"identifier","colorTemperature" );
		temVal = ((u16)(*(info+11))<<8)|*(info+10);
		NumberToStr( temVal,numBuf);
		cJSON_AddStringToObject( item2,"value",(char*)numBuf );

		cJSON_AddItemToArray(pro_json, item1);
		cJSON_AddItemToArray(pro_json, item2);
	}else if( (*(info+6)==SECNE_TRIGGER_1)||(*(info+6)==SECNE_TRIGGER_2)||(*(info+6)==SECNE_TRIGGER_3) )
	{
		iden = cJSON_CreateObject();
		if( *(info+8)==1 )
		{
			cJSON_AddStringToObject( iden,"identifier","scene1" );
		}else if( *(info+8)==2 )
		{
			cJSON_AddStringToObject( iden,"identifier","scene2" );
		}else if( *(info+8)==3 )
		{
			cJSON_AddStringToObject( iden,"identifier","scene3" );
		}
		cJSON_AddStringToObject( iden,"Value","1" );
		cJSON_AddItemToArray( pro_json,iden );
	}else
	{
		iden = cJSON_CreateObject();
		if( *(info+6)==POWERSTATE_1 )
		{
			cJSON_AddStringToObject( iden,"identifier","powerstate_1" );
		}else if( *(info+6)==POWERSTATE_2 )
		{
			cJSON_AddStringToObject( iden,"identifier","powerstate_2" );
		}else if( *(info+6)==POWERSTATE_3 )
		{
			cJSON_AddStringToObject( iden,"identifier","powerstate_3" );
		}else if( *(info+6)==POWERSTATE )
		{
			cJSON_AddStringToObject( iden,"identifier","powerstate" );
			printf("powerstate_hf\n");
		}else if( *(info+6)==MODE )
		{
			cJSON_AddStringToObject( iden,"identifier","mode" );
		}else if( *(info+6)==CURTAINPOSITION )
		{
			cJSON_AddStringToObject( iden,"identifier","curtainPosition" );
		}else if( *(info+6)==STOP )
		{
			cJSON_AddStringToObject( iden,"identifier","stop" );
		}else if( *(info+6)==BRIGHTNESS )
		{
			cJSON_AddStringToObject( iden,"identifier","brightness" );
		}else if( *(info+6)==COLORTEMPERATURE )
		{
			cJSON_AddStringToObject( iden,"identifier","colorTemperature" );
		}else if( *(info+6)==WHOLEBEDLIFT )
		{
			cJSON_AddStringToObject( iden,"identifier","wholeBedLift" );
		}else if( *(info+6)==HEADCONTROL )
		{
			cJSON_AddStringToObject( iden,"identifier","headcontrol" );
		}else if( *(info+6)==FOOTCONTROL )
		{
			cJSON_AddStringToObject( iden,"identifier","footControl" );
		}else if( *(info+6)==WFL_LENGHT )
		{
			cJSON_AddStringToObject( iden,"identifier","lampstriplength" );
		}
		else if( *(info+6)==MAJIANG )
		{
			cJSON_AddStringToObject( iden,"identifier","mahjongCode" );
			
			
		}

		uint16_t vall = 0;

        if( *(info+6)==MAJIANG )
        {
        	cJSON_AddNumberToObject(iden,"Value",*(info+8));
        	goto mahjong_exit;
        }
		vall = *(info+9);
		vall <<= 8;
		vall |= *(info+8);
		NumberToStr( vall,(u8*)str);
		cJSON_AddStringToObject( iden,"Value",str );

		if( (*(info+7)==17)||(*(info+7)==18) )
		{
			if( *(info+9)==0 )
			{
				cJSON_AddStringToObject( iden,"power","100" );
			}else if( *(info+9)==1 )
			{
				cJSON_AddStringToObject( iden,"power","75" );
			}else if( *(info+9)==2 )
			{
				cJSON_AddStringToObject( iden,"power","50" );
			}else if( *(info+9)==3 )
			{
				cJSON_AddStringToObject( iden,"power","25" );
			}else if( *(info+9)==4 )
			{
				cJSON_AddStringToObject( iden,"power","0" );
			}
		}
		mahjong_exit:
		cJSON_AddItemToArray( pro_json,iden );
	}

	cJSON_AddItemToObject( dat,"properties",pro_json);
	cJSON_AddItemToObject( response_root,"data",dat);

	char *response= cJSON_PrintUnformatted(response_root);
	if( user_mqtt_publishs( topic,response )==0 )
	{
		#if( DEBUG_ENABLE )
		printf("Pub %s: %s\n",topic,response);
		#endif
		ret = 1;
	}
	free(response);
	cJSON_Delete(response_root);
	return ret;
}










