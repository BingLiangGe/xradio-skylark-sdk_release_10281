/*
 * user_device_list.c
 *
 *  Created on: 2023年4月7日
 *      Author: Administrator
 */
#include "user_offline.h"
#include "net/HTTPClient/HTTPCUsr_api.h"
#include "mbedtls/mbedtls.h"
#include "listenai_uart.h"

#ifdef hotel_data_separate
#define DEV_LIST_URL	"http://47.100.211.192:7774/api/open/device/list?masterDeviceId="
#else
#define DEV_LIST_URL	"https://newapp.lj-smarthome.com/api/open/device/list?masterDeviceId="
#endif
//byte0: all len,
//byte1: type,
//byte2: name len,
//byte3: device id len,
//name,
//device id
uint8_t *pDeviceList = NULL;
uint8_t gucRequestOffolineIr = 0;
uint8_t irSendReply = 0;
uint8_t local_scene_status=0;
uint8_t local_scene_time=0;

//sta 0:close 1:open 
void set_insert_status(uint8_t sta)
{
	local_scene_status = sta;
	local_scene_time = 150;
	#if(GATEWAY_TYPE!=2)
	set_scene_execute();
	#endif
}

void execute_insert_scene(void)
{
	if(local_scene_time)
	{
		local_scene_time--;
		if(local_scene_time == 0)
		{
			if(local_scene_status)
				open_all();
			else
				closed_all();

			local_scene_status=0;
				
		}
	}
	
}

uint8_t request_offline_ir(void)
{
	if( gucRequestOffolineIr )
	{
		gucRequestOffolineIr = 0;
		return 1;
	}
	return 0;
}

uint8_t abnormal_offline_ir(void)
{
	return irSendReply;
}


const char AirTempName[15][32] = {
	"kong1 tiao2 shi2 liu4 du4",
	"kong1 tiao2 shi2 qi1 du4",
	"kong1 tiao2 shi2 ba1 du4",
	"kong1 tiao2 shi2 jiu3 du4",
	"kong1 tiao2 er4 shi2 du4",
	"kong1 tiao2 er4 shi2 yi1 du4",
	"kong1 tiao2 er4 shi2 er4 du4",
	"kong1 tiao2 er4 shi2 san1 du4",
	"kong1 tiao2 er4 shi2 si4 du4",
	"kong1 tiao2 er4 shi2 wu3 du4",
	"kong1 tiao2 er4 shi2 liu4 du4",
	"kong1 tiao2 er4 shi2 qi1 du4",
	"kong1 tiao2 er4 shi2 ba1 du4",
	"kong1 tiao2 er4 shi2 jiu3 du4",
	"kong1 tiao2 san1 shi2 du4"
};


void get_item_data(char *source, char *item, uint8_t *len)
{
	*len = 0;
	while( (*len) < 64)
	{
		if( (*source=='"') || (*source==',') )
		{
			*item = 0;
			return;
		}else
		{
			*item = *source ;
			item++;
			source++;
			(*len)++;
		}
	}
}

void str_space_convert(char *source,uint8_t len,char *out)
{
	uint8_t j=0,k=0;
	for( j=0;j<len;j++)
	{
		if( *source== ' ' )
		{
			*(out+k) = '%';k++;
			*(out+k) = '2';k++;
			*(out+k) = '0';k++;
		}else
		{
			*(out+k) = *source;k++;
		}
		source++;
	}
}
void device_list_init(void)
{
	if( pDeviceList==NULL )
	{
		pDeviceList = (char *)psram_malloc( 2048 );
	}
	memset( pDeviceList,0,2048 );
	read_device_list( pDeviceList,2048 );
	if( (*(pDeviceList+0)>100)||(*(pDeviceList+1)>50)||(*(pDeviceList+2)>40)||(*(pDeviceList+3)>40) )
	{
		memset( pDeviceList,0,2048 );
	}
	printf_device_list();
}
char requst_server_device_list(void)
{
	uint16_t listIdx=0,listItem = 0;

	if( get_ota_status() )
	{
		return -1;
	}
	HTTPParameters *http_param = (HTTPParameters *)psram_malloc(sizeof(HTTPParameters));
	memset((char*)http_param,0,sizeof(HTTPParameters) );
	if (http_param == NULL)
	{
		return -1;
	}
	sprintf( http_param->Uri,"%s%s",DEV_LIST_URL,gateway_mac_address() );

	http_param->HttpVerb = VerbGet;
    http_param->nTimeout = 30;
    http_param->AuthType=AuthSchemaNone;
    http_param->Flags=0;
    http_param->pData=NULL;
    http_param->pLength=0;
    //printf("...http url->%s\n",http_param->Uri);
	if ( HTTPC_open(http_param)!=0 )
	{
  		printf("http open err.. \n");
		HTTPC_close(http_param);
		psram_free(http_param);
  		return -1;
  	}

	if ( HTTPC_request(http_param, NULL)!=0 )
	{
		printf("http request err.. \n");
		HTTPC_close(http_param);
		psram_free(http_param);
  		return -1;
  	}

	HTTP_CLIENT http_client = {0};
  	if ( HTTPC_get_request_info(http_param, &http_client)!= 0 )
	{
  		printf("http get request info err..\n");
		HTTPC_close(http_param);
		psram_free(http_param);
  		return -1;
  	}

	uint8_t *buf=psram_malloc(2048);
	uint8_t *list = psram_malloc(2048);
	if( buf==NULL )
	{
		HTTPC_close(http_param);
		psram_free(http_param);
		return -1;
	}
	memset(buf, 0, 2048);
	memset(list, 0, 2048);

  	if( (http_client.TotalResponseBodyLength!=0)||(http_client.HttpFlags&HTTP_CLIENT_FLAG_CHUNKED) )
  	{
  		uint16_t received = 0,saveIdx = 0;
  		uint16_t sIdx=0, eIdx=0, idIdx=0,tmp;
  		uint8_t itemLen =0;
  		char item[32] = {0};
  		int ret = 0;
  		while(1)
  		{
			ret =  HTTPC_read(http_param,&buf[saveIdx],(2048-saveIdx),&received);
			//if( ret==HTTP_CLIENT_SUCCESS )
			printf("\n----------saveIdx=%d,received=%d-------------\n",saveIdx,received);
			if( (ret==HTTP_CLIENT_SUCCESS)||( ret==HTTP_CLIENT_EOS ) )
			{
				saveIdx += received;

				while( sIdx< saveIdx)
				{
					tmp = SearchSubStr( &buf[sIdx],(saveIdx-sIdx), "\"status\"",8);
					if( tmp && ((sIdx+tmp)<saveIdx) )
					{
						listItem = 4;
						tmp = SearchSubStr( &buf[sIdx],(saveIdx-sIdx), "\"productId\":\"" ,13);
						if( tmp )
						{
							sIdx += tmp ;
							get_item_data( &buf[sIdx],item, &itemLen);
							sIdx += itemLen ;

							*(list+listIdx+1) = get_product_type(item);
							//printf("type %d, ",*(list+listIdx+1) );
						}
						tmp = SearchSubStr( &buf[sIdx],(saveIdx-sIdx), "\"customName\":\"" ,14);
						if( tmp )
						{
							sIdx += tmp ;
							get_item_data( &buf[sIdx],item, &itemLen);
							sIdx += itemLen ;

							*(list+listIdx+2) = itemLen ;
							memcpy( (list+listIdx+4),item,itemLen );
							listItem += itemLen ;

							//printf("Name:%s, ", item );
						}
						tmp = SearchSubStr( &buf[sIdx],(saveIdx-sIdx), "\"deviceId\":\"" ,12);
						if( tmp )
						{
							sIdx += tmp ;
							get_item_data( &buf[sIdx],item, &itemLen);
							sIdx += itemLen ;

							*(list+listIdx+3) = itemLen ;
							memcpy( (list+listIdx+listItem),item,itemLen );
							listItem += itemLen ;

							//printf("Id:%s\n", item );
						}
						*(list+listIdx+0) = listItem ;
						listIdx += listItem ;

						sIdx += 10;
					}else
					{
						if( sIdx< saveIdx)
						{
							memcpy( &buf[0],&buf[sIdx],(saveIdx-sIdx) );
							memset( &buf[(saveIdx-sIdx)],0,(2048-(saveIdx-sIdx)) );
							saveIdx -= sIdx ;
						}else
						{
							memset( &buf[0],0,2048 );
							saveIdx = 0;
						}
						sIdx = 0;
						break;
					}
				}
				if( ret==HTTP_CLIENT_EOS )break;
			}else if( ret==HTTP_CLIENT_EOS )
			{
				saveIdx += received;
				break;
			}else
			{
				printf("request device list err ..%d\n",ret);
				HTTPC_close(http_param);
				psram_free(http_param);
				psram_free(buf);
				psram_free(list);
				return -1;
			}
  		}
		if( SearchSubStr( list,2000, pDeviceList,2000)==0 )
		{
			memcpy(pDeviceList,list,2048);
			write_device_list(list,2048);
		}
	}

	HTTPC_close(http_param);
	psram_free(http_param);
	psram_free(buf);
	psram_free(list);
	return 0;
}

#if 1
static int read_size=0;
//static int total_size=0;
static int cur_count=0;

int read_msg_data_parse(char *msg,uint8_t *buf,uint16_t offest,uint16_t msgLen)
{

	if(msgLen < offest)
	{
	    printf("read_msg_data_parse data sizeof %d\n",msgLen);
		cur_count=msgLen;
	    memcpy( buf,msg,msgLen );
		return HTTP_CLIENT_EOS;
	}
	else
	{

	    printf("read_msg_data_parse data sizeof over 2048,%d\n",msgLen);
		if(msgLen > offest)
		{
			printf("read_msg_data_parse data sizeof %d\n",msgLen);
			cur_count=3000;
			memcpy( buf,msg,3000 );
			return HTTP_CLIENT_EOS;
		}

#if 0
	    if(offest>= 0)//if(read_size < msgLen)
	    {
			cur_count = offest;
			//total_size+=read_size;		
			memcpy( buf,msg+read_size,offest );	
			read_size += offest;
			return (0x20);
	    }
		//else
		//{
		//	return 0x60;
		//}		
#endif		
        return 0x60;
	}
}

char requst_server_subdevice_list(char *msg,uint16_t msgLen)
{
	uint16_t listIdx=0,listItem = 0;

	if( get_ota_status() )
	{
		return -1;
	}

	uint8_t *buf=psram_malloc(3072);
	uint8_t *list = psram_malloc(2048);

    cur_count=read_size=0;

	memset(buf, 0, 3072);
	memset(list, 0, 2048);
	if( buf==NULL )
	{
		psram_free(buf);
		return -1;
	}
	if( list==NULL )
	{
		psram_free(list);
		return -1;
	}


  	{
  		uint16_t saveIdx = 0;
  		uint16_t sIdx=0, eIdx=0, idIdx=0,tmp;
  		uint8_t itemLen =0;
  		char item[32] = {0};
  		int ret = 0;
        		
  		while(1)
  		{

			//ret =  HTTPC_read(http_param,&buf[saveIdx],(2048-saveIdx),&received);
            ret =  read_msg_data_parse(msg,&buf[saveIdx],(3072-saveIdx),msgLen);
			
			if(( ret == HTTP_CLIENT_EOS )||( ret == 0x20 ))
			{
				saveIdx += cur_count;

				while( sIdx< saveIdx)
				{
					tmp = SearchSubStr( &buf[sIdx],(saveIdx-sIdx), "\"status\"",8);
					if( tmp && ((sIdx+tmp)<saveIdx) )
					{
						listItem = 4;
						tmp = SearchSubStr( &buf[sIdx],(saveIdx-sIdx), "\"productId\":\"" ,13);
						if( tmp )
						{
							sIdx += tmp ;
							get_item_data( &buf[sIdx],item, &itemLen);
							sIdx += itemLen ;

							*(list+listIdx+1) = get_product_type(item);
							printf("type %d, ",*(list+listIdx+1) );
						}
						tmp = SearchSubStr( &buf[sIdx],(saveIdx-sIdx), "\"customName\":\"" ,14);
						if( tmp )
						{
							sIdx += tmp ;
							get_item_data( &buf[sIdx],item, &itemLen);
							sIdx += itemLen ;

							*(list+listIdx+2) = itemLen ;
							memcpy( (list+listIdx+4),item,itemLen );
							listItem += itemLen ;

							printf("Name:%s, ", item );
						}
						tmp = SearchSubStr( &buf[sIdx],(saveIdx-sIdx), "\"deviceId\":\"" ,12);
						if( tmp )
						{
							sIdx += tmp ;
							get_item_data( &buf[sIdx],item, &itemLen);
							sIdx += itemLen ;

							*(list+listIdx+3) = itemLen ;
							memcpy( (list+listIdx+listItem),item,itemLen );
							listItem += itemLen ;

							printf("Id:%s\n", item );
						}
						*(list+listIdx+0) = listItem ;
						listIdx += listItem ;

						sIdx += 10;
					}else
					{
						if( sIdx< saveIdx)
						{
							memcpy( &buf[0],&buf[sIdx],(saveIdx-sIdx) );
							memset( &buf[(saveIdx-sIdx)],0,(3072-(saveIdx-sIdx)) );
							saveIdx -= sIdx ;
						}else
						{
							memset( &buf[0],0,3072 );
							saveIdx = 0;
						}
						sIdx = 0;
						break;
					}
				}//2
				if( ret==HTTP_CLIENT_EOS )break;
			}
			if( ret==0x20 )
			{
				//saveIdx += cur_count;
				//break;
			}else
			{
				printf("request device list err ..%d\n",ret);
				psram_free(buf);
				psram_free(list);
				return -1;
			}
  		}//1
#if 0//test
        int i=0;
		printf("\npDeviceList:");
		for(i=0;i<2000;i++)
		{
			if(i%16 == 0)
				printf("\n");
			printf("%c",pDeviceList[i]);
		}
		printf("\nlist:");
		for(i=0;i<2000;i++)
		{
			if(i%16 == 0)
				printf("\n");
			printf("%c",list[i]);
		}
#endif
		
		if( SearchSubStr( list,2000, pDeviceList,2000)==0 )
		{
			memcpy(pDeviceList,list,2048);
			write_device_list(list,2048);
		}
	}
	psram_free(buf);
	psram_free(list);
	return 0;
}
#endif

char request_scene( char *word,uint8_t wordlen )
{
	if( get_ota_status() )
	{
		return -1;
	}

	HTTPParameters *http_param = (HTTPParameters *)psram_malloc(sizeof(HTTPParameters));
	if (http_param == NULL)
	{
		return -1;
	}
	char wordbuf[64]={0};
	str_space_convert(word,wordlen,wordbuf);
	sprintf( http_param->Uri,"https://newapp.lj-smarthome.com/api/open/scene/trigger?masterId=%s&keyWord=%s",gateway_mac_address(),wordbuf );
	#if( DEBUG_ENABLE )
	printf("url->%s\n",http_param->Uri);
	#endif
	http_param->HttpVerb = VerbGet;
    http_param->nTimeout = 10;
    http_param->AuthType=AuthSchemaNone;
    http_param->Flags=0;
    http_param->pData=NULL;
    http_param->pLength=0;
    //printf("...http url->%s\n",http_param->Uri);
	if ( HTTPC_open(http_param)!=0 )
	{
  		printf("http open err.. \n");
		HTTPC_close(http_param);
		psram_free(http_param);
  		return -1;
  	}

	if ( HTTPC_request(http_param, NULL)!=0 )
	{
		printf("http request err.. \n");
		HTTPC_close(http_param);
		psram_free(http_param);
  		return -1;
  	}

	HTTP_CLIENT http_client = {0};
  	if ( HTTPC_get_request_info(http_param, &http_client)!= 0 )
	{
  		printf("http get request info err..\n");
		HTTPC_close(http_param);
		psram_free(http_param);
  		return -1;
  	}

	uint8_t *buf=psram_malloc(512);
	if( buf==NULL )
	{
		HTTPC_close(http_param);
		psram_free(http_param);
		return -1;
	}
	if( (http_client.TotalResponseBodyLength!=0)||(http_client.HttpFlags&HTTP_CLIENT_FLAG_CHUNKED) )
	{
		int ret,received;
		while(1)
		{
			ret =  HTTPC_read(http_param,buf,512,&received);
			if( ret==HTTP_CLIENT_SUCCESS )
			{

			}else if( ret==HTTP_CLIENT_EOS )
			{
				#if( DEBUG_ENABLE )
				printf("response scene:%s\n",buf);
				#endif
				break;
			}else
			{
				printf("request device list err ..%d\n",ret);
				HTTPC_close(http_param);
				psram_free(http_param);
				psram_free(buf);
				return -1;
			}
		}
	}
	HTTPC_close(http_param);
	psram_free(http_param);
	psram_free(buf);
	return 0;
}

char request_ir_code( char *word, uint8_t wordlen )
{
	if( get_ota_status()||(wifi_connect_status()==0) )
	{
		return -1;
	}
	gucRequestOffolineIr = 1;
	gucFlashOprateFlag = 1;
	uint8_t wordbuf[64]={0};
	HTTPParameters *http_param = (HTTPParameters *)psram_malloc(sizeof(HTTPParameters));
	if (http_param == NULL)
	{
		gucFlashOprateFlag = 0;
		return -1;
	}
	str_space_convert(word,wordlen, wordbuf);
	sprintf( http_param->Uri,"https://newapp.lj-smarthome.com/api/open/device/getIrCode?masterId=%s&keyWord=%s",gateway_mac_address(),wordbuf );
#if( DEBUG_ENABLE )
	printf("url->%s\n",http_param->Uri);
#endif
	http_param->HttpVerb = VerbGet;
    http_param->nTimeout = 30;
    http_param->AuthType=AuthSchemaNone;
    http_param->Flags=0;
    http_param->pData=NULL;
    http_param->pLength=0;
    //printf("...http url->%s\n",http_param->Uri);
	if ( HTTPC_open(http_param)!=0 )
	{
  		printf("http open err.. \n");
		HTTPC_close(http_param);
		psram_free(http_param);
		gucFlashOprateFlag = 0;
  		return -1;
  	}

	if ( HTTPC_request(http_param, NULL)!=0 )
	{
		printf("http request err.. \n");
		HTTPC_close(http_param);
		psram_free(http_param);
		gucFlashOprateFlag = 0;
  		return -1;
  	}
/*
	HTTP_CLIENT http_client = {0};
  	if ( HTTPC_get_request_info(http_param, &http_client)!= 0 )
	{
  		printf("http get request info err..\n");
		HTTPC_close(http_param);
		psram_free(http_param);
		gucFlashOprateFlag = 0;
  		return -1;
  	}

	uint8_t *buf=psram_malloc(512);
	if( buf==NULL )
	{
		HTTPC_close(http_param);
		psram_free(http_param);
		gucFlashOprateFlag = 0;
		return -1;
	}
	if( (http_client.TotalResponseBodyLength!=0)||(http_client.HttpFlags&HTTP_CLIENT_FLAG_CHUNKED) )
	{
		int ret,received=0;
		while(1)
		{
			ret =  HTTPC_read(http_param,buf,512,&received);
			if( ret==HTTP_CLIENT_SUCCESS )
			{

			}else if( ret==HTTP_CLIENT_EOS )
			{
				#if( DEBUG_ENABLE )
				printf("ir response:%s\n",buf);
				#endif
				break;
			}else
			{
				printf("request device list err ..%d\n",ret);
				HTTPC_close(http_param);
				psram_free(http_param);
				psram_free(buf);
				gucFlashOprateFlag = 0;
				return -1;
			}
		}
	}
*/
	HTTPC_close(http_param);
	psram_free(http_param);
	gucFlashOprateFlag = 0;


	return 0;
}

u8 gucRequestListFlag = 0;
u8 gucStartRequestList = 0;
void request_device_list_process(u16 t)
{
	if( gucStartRequestList )
	{
		if( (gucRequestListFlag==0)&&get_timetick_span(t)>250 )
		{
			gucRequestListFlag = 1;
			//requst_server_device_list();
			request_toServerData(NULL,0);//jeff update
			gucStartRequestList = 0;
		}else if( gucRequestListFlag )
		{
			gucStartRequestList = 0;
		}
	}
}
void start_requst_list(u8 type)
{
	if( type )
	{
		gucRequestListFlag = 0;
	}
	if( gucRequestListFlag==0 )
	{
		gucStartRequestList = 1;
	}
}

void device_operate(char type,char opre,char *did)
{
	u8 save[16] = {0};
	u16 addr;
	switch( type )
	{
		case 0:
		{
			if( *(did+13)=='0' )
			{
				relay_control( POWERSTATE_1,opre );
				sync_control_update( 1,1,opre );
			}else
			{
				relay_control( POWERSTATE_2,opre );
				sync_control_update( 1,2,opre );
			}
			break;
		}
		case 1:
		case 2:
		case 3:
		case 4:
		case 5:
		case 6:
		case 8:
		case DANHUO_SW1_TYPE :
		case DANHUO_SW2_TYPE :
		case DANHUO_SW3_TYPE :
		{
			save[0] = 1;
			addr = get_element_addr_byDidStr( did );
			save[3] = PUB_SET_MSG;
			save[4] = (u8)(addr>>8);
			save[5] = (u8)(addr>>0);
			if( (type==1)||(type==4)||(type==5)||(type==6)||(type==8)||(type==DANHUO_SW1_TYPE) )
			{
				save[6] = POWERSTATE ;
			}else if( *(did+13)=='0' )
			{
				save[6] = POWERSTATE_1 ;
			}else if( *(did+13)=='1' )
			{
				save[6] = POWERSTATE_2 ;
			}else if( *(did+13)=='2' )
			{
				save[6] = POWERSTATE_3 ;
			}
			save[7] = type ;
			save[8] = opre ;
			save[14] = rand();
			InsertData(MeshSendBuf,save);

			if( (opre==0)||(opre==1) )
			{
				if( save[6]==POWERSTATE_2 )
				{
					addr += 1;
				}else if( save[6]==POWERSTATE_3 )
				{
					addr += 2;
				}
				sync_control_update( 1,addr,opre );
			}
			break;
		}
		default:break;
	}
}
#if 0
char match_keywork(char *keywork,uint8_t len,uint8_t startIdx,char oprerate)
{
	char ret = 0;
	uint8_t packlen,type,dIdx;
	uint16_t idx=0;
	while( *(pDeviceList+idx) )
	{
		packlen = *(pDeviceList+idx);
		if( *(pDeviceList+idx+2)==(len-startIdx) )
		{
			if( SearchSubStr( (keywork+startIdx),(len-startIdx),(pDeviceList+idx+4),(len-startIdx) ) )
			{
				type = *(pDeviceList+idx+1);
				dIdx = (4 + *(pDeviceList+idx+2) );
				device_operate( type,oprerate,(pDeviceList+idx+dIdx) );
				ret = 1;
			}
		}
		idx += packlen;
	}
	return ret;
}
#endif
char match_keywork(char *keywork,uint8_t len,char oprerate)
{
	char ret = 0;
	uint8_t packlen,type,dIdx;
	uint16_t idx=0;
	int i;

	while( *(pDeviceList+idx) )
	{
		packlen = *(pDeviceList+idx);
		if( SearchSubStr( keywork,len,(pDeviceList+idx+4),*(pDeviceList+idx+2) ) )
		{
			type = *(pDeviceList+idx+1);
			dIdx = (4 + *(pDeviceList+idx+2) );
			//printf("\njeff:%d,%d,%d,%s\n",type,oprerate,dIdx,(pDeviceList+idx+dIdx));
			device_operate( type,oprerate,(pDeviceList+idx+dIdx) ); 
			ret = 1;
		}
		idx += packlen;
	}
	return ret;
}

char match_keywork1(char *keywork,uint8_t len,char oprerate)
{
	char ret = 0;
	uint8_t packlen,type,dIdx;
	uint16_t idx=0;
	int i;

	while( *(pDeviceList+idx) )
	{
		packlen = *(pDeviceList+idx);
		if( SearchSubStr1( keywork,len,(pDeviceList+idx+4),*(pDeviceList+idx+2) ) )
		{
			type = *(pDeviceList+idx+1);
			dIdx = (4 + *(pDeviceList+idx+2) );
			//printf("\njeff:%d,%d,%d,%s\n",type,oprerate,dIdx,(pDeviceList+idx+dIdx));
			device_operate( type,oprerate,(pDeviceList+idx+dIdx) ); 
			ret = 1;
		}
		idx += packlen;
	}
	return ret;
}

void printf_device_list(void)
{
	//all len,type,name len,device id len,name,device id
	uint8_t packlen;
	uint16_t idx=0;
	while( *(pDeviceList+idx) )
	{
		packlen = *(pDeviceList+idx);
		printf(":%d,%.*s\n",*(pDeviceList+idx+1),*(pDeviceList+idx+2),(pDeviceList+idx+4) );

		idx += packlen;
	}
}
char match_device(char *keywork,uint8_t len )
{
	char ret = 0;
	uint8_t packlen,type,dIdx;
	uint16_t idx=0;
	while( *(pDeviceList+idx) )
	{
		packlen = *(pDeviceList+idx);
		if( SearchSubStr( keywork,len,(pDeviceList+idx+4),*(pDeviceList+idx+2) ) )
		{
			ret = 1;
		}
		idx += packlen;
	}
	return ret;
}

//净化器IR编码 9*40
const uint8_t JingHuaQiCode[9][44] = {
	{0x20,0x00,0x00,0x00,0x00,0x0f,0x38,0x82,0x67,0x02,0x23,0x82,0x67,0x06,0x9a,0xc1,0x23,0x28,0xC2,0x00,0x11,0x94,0xc3,0x00,0x20,0x80,0x7F,0x20,0xDF,0xC2,0x00,0x99,0x84,0xc1,0x23,0xa2,0xc2,0x00,0x12,0x3d},//0,open/close
	{0x20,0x00,0x00,0x00,0x00,0x0f,0x38,0x82,0x67,0x02,0x23,0x82,0x67,0x06,0x9a,0xc1,0x23,0x28,0xC2,0x00,0x11,0x94,0xc3,0x00,0x20,0x80,0x7F,0xC0,0x3F,0xC2,0x00,0x99,0x84,0xc1,0x23,0xa2,0xc2,0x00,0x12,0x3d},//1,stop
	{0x20,0x00,0x00,0x00,0x00,0x0f,0x38,0x82,0x67,0x02,0x23,0x82,0x67,0x06,0x9a,0xc1,0x23,0x28,0xC2,0x00,0x11,0x94,0xc3,0x00,0x20,0x80,0x7F,0xE0,0x1F,0xC2,0x00,0x99,0x84,0xc1,0x23,0xa2,0xc2,0x00,0x12,0x3d},//2,lowSpeed
	{0x20,0x00,0x00,0x00,0x00,0x0f,0x38,0x82,0x67,0x02,0x23,0x82,0x67,0x06,0x9a,0xc1,0x23,0x28,0xC2,0x00,0x11,0x94,0xc3,0x00,0x20,0x80,0x7F,0x60,0x9F,0xC2,0x00,0x99,0x84,0xc1,0x23,0xa2,0xc2,0x00,0x12,0x3d},//3,middleSpeed
	{0x20,0x00,0x00,0x00,0x00,0x0f,0x38,0x82,0x67,0x02,0x23,0x82,0x67,0x06,0x9a,0xc1,0x23,0x28,0xC2,0x00,0x11,0x94,0xc3,0x00,0x20,0x80,0x7F,0x10,0xEF,0xC2,0x00,0x99,0x84,0xc1,0x23,0xa2,0xc2,0x00,0x12,0x3d},//4,highSpeed
	{0x20,0x00,0x00,0x00,0x00,0x0f,0x38,0x82,0x67,0x02,0x23,0x82,0x67,0x06,0x9a,0xc1,0x23,0x28,0xC2,0x00,0x11,0x94,0xc3,0x00,0x20,0x80,0x7F,0xA0,0x5F,0xC2,0x00,0x99,0x84,0xc1,0x23,0xa2,0xc2,0x00,0x12,0x3d},//5,mute
	{0x20,0x00,0x00,0x00,0x00,0x0f,0x38,0x82,0x67,0x02,0x23,0x82,0x67,0x06,0x9a,0xc1,0x23,0x28,0xC2,0x00,0x11,0x94,0xc3,0x00,0x20,0x80,0x7F,0x90,0x6F,0xC2,0x00,0x99,0x84,0xc1,0x23,0xa2,0xc2,0x00,0x12,0x3d},//6,light
	{0x20,0x00,0x00,0x00,0x00,0x0f,0x38,0x82,0x67,0x02,0x23,0x82,0x67,0x06,0x9a,0xc1,0x23,0x28,0xC2,0x00,0x11,0x94,0xc3,0x00,0x20,0x80,0x7F,0x80,0x7F,0xC2,0x00,0x99,0x84,0xc1,0x23,0xa2,0xc2,0x00,0x12,0x3d},//7,dowm
	{0x20,0x00,0x00,0x00,0x00,0x0f,0x38,0x82,0x67,0x02,0x23,0x82,0x67,0x06,0x9a,0xc1,0x23,0x28,0xC2,0x00,0x11,0x94,0xc3,0x00,0x20,0x80,0x7F,0x40,0xBF,0xC2,0x00,0x99,0x84,0xc1,0x23,0xa2,0xc2,0x00,0x12,0x3d}//8,up
};

const uint8_t MahjongCode[10][4] = {
	{176,33,1,3},//0,72
	{176,30,2,3},//1,84
	{176,25,3,3},//2,96
	{176,23,4,3},//3,100
	{176,19,5,3},//4,108
	{176,16,6,3},//5,112
	{176,15,7,3},//6,116
	{176,14,8,3},//7,120
	{176,9 ,9,3},//8,136
	{176,5 ,10,3},//9,144
};
			
char purifier_move_code(uint8_t *dat)
{
	if( *(dat+0)==JingHuaQiCode[7][0] )
	{
		uint8_t packLen = 0;
		packLen = *(dat+0);
		if( SearchSubStr(dat, (packLen+1), JingHuaQiCode[7], (packLen+1)) )
		{
			return 1;
		}else if( SearchSubStr(dat, (packLen+1), JingHuaQiCode[8], (packLen+1)) )
		{
			return 1;
		}
	}
	return 0;
}
uint8_t gucPurifierWind = 1;
char offline_process(char *keywork,uint8_t len)
{
	if( pDeviceList==NULL )
	{
		return -1;
	}
	printf("\n>>>>>%s,%d<<<<<<\n",keywork,len);
	//char name[32] = {0};
	//uint8_t oprateType = 0;
	uint8_t sRet = 0;
    gucRequestOffolineIr=0;
	sRet = SearchSubStr( keywork,len,"kong1 tiao2",11);//空调
	if( sRet )
	{
		if( match_device( "kong1 tiao2",11 ) )
		{
#if 0
			if( SearchSubStr( keywork,len,"wen1 du4",8) )
			{
				uint8_t val;
				val = air_temp_val() ;
				if( SearchSubStr( keywork,len,"gao1",4) )//调高温度
				{
					val += 1 ;
					if( val>30 )val = 30;
				}else //调低温度
				{
					if(val<17 )val = 17;
					val -= 1;
				}
				if( request_ir_code( AirTempName[(val-16)],strlen(AirTempName[(val-16)]) )==0 )
				{
					return 1;
				}
			}else
			{
				if( request_ir_code( keywork,len )==0 )
				{
					return 1;
				}
			}
#endif
           irSendReply = 1;
		   aiui_audio_stop();
		   gucGetOutlineCmd  = 1;
         
           request_gateway_code(keywork,len);
			
		}
		return 0;
	}

	sRet = SearchSubStr( keywork,len,"feng1 shan4",11);//风扇
	if( sRet )
	{
#if 0
		if( request_ir_code( keywork,len )==0 )
		{
			return 1;
		}
		return 0;
#else
        irSendReply = 1;
        request_gateway_code(keywork,len);
        return 0;
#endif
	}

	//sRet = SearchSubStr( keywork,len,"jing4 hua4 qi4",14);//净化器
	sRet = SearchSubStr( keywork,len,"jing4 hua4",10);//净化器
	#if( GATEWAY_TYPE!=2 )
	if( sRet && (match_device( keywork,len )==0) )
	{
		sRet = 0;
	}
	#endif
	if( sRet )
	{
		if( SearchSubStr( keywork,len,"zhao4",strlen("zhao4") ) )//打开或者关闭照明
		{
			save_signal_data( 1,JingHuaQiCode[6],40 );
			save_preirbuf( JingHuaQiCode[6],40 );
		}else if( SearchSubStr( keywork,len,"kai1",strlen("kai1") ) )//打开净化器
		{
			save_signal_data( 1,JingHuaQiCode[0],40 );
			save_preirbuf( JingHuaQiCode[0],40 );
		}else if( SearchSubStr( keywork,len,"guan1",strlen("guan1") ) )//关闭净化器
		{
			save_signal_data( 1,JingHuaQiCode[0],40 );
			save_preirbuf( JingHuaQiCode[0],40 );
		}else if( SearchSubStr( keywork,len,"ting2 zhi3",strlen("ting2 zhi3") ) )//停止净化器
		{
			save_signal_data( 1,JingHuaQiCode[1],40 );
			save_preirbuf( JingHuaQiCode[1],40 );
		}else if( SearchSubStr( keywork,len,"di1 su4 feng1",strlen("di1 su4 feng1") ) )//低速风
		{
			gucPurifierWind = 0;
			save_signal_data( 1,JingHuaQiCode[2],40 );
			save_preirbuf( JingHuaQiCode[2],40 );
		}else if( SearchSubStr( keywork,len,"zhong1 su4 feng1",strlen("zhong1 su4 feng1") ) )//中速风
		{
			gucPurifierWind = 1;
			save_signal_data( 1,JingHuaQiCode[3],40 );
			save_preirbuf( JingHuaQiCode[3],40 );
		}else if( SearchSubStr( keywork,len,"gao1 su4 feng1",strlen("gao1 su4 feng1") ) )//高速风
		{
			gucPurifierWind = 2;
			save_signal_data( 1,JingHuaQiCode[4],40 );
			save_preirbuf( JingHuaQiCode[4],40 );
		}else if( SearchSubStr( keywork,len,"jing4 yin1",strlen("jing4 yin1") ) )//静音
		{
			save_signal_data( 1,JingHuaQiCode[5],40 );
			save_preirbuf( JingHuaQiCode[5],40 );
		}else if( SearchSubStr( keywork,len,"shang4 sheng1",strlen("shang4 sheng1") ) )//上升
		{
			save_signal_data( 1,JingHuaQiCode[8],40 );
			save_preirbuf( JingHuaQiCode[8],40 );
		}else if( SearchSubStr( keywork,len,"xia4 jiang4",strlen("xia4 jiang4") ) )//下降
		{
			save_signal_data( 1,JingHuaQiCode[7],40 );
			save_preirbuf( JingHuaQiCode[7],40 );
		}else if( SearchSubStr( keywork,len,"xiao3 dian3 feng1",strlen("xiao3 dian3 feng1") ) )//小点风
		{
			if(gucPurifierWind)gucPurifierWind--;
			save_signal_data( 1,JingHuaQiCode[gucPurifierWind+2],40 );
			save_preirbuf( JingHuaQiCode[gucPurifierWind+2],40 );
		}else if( SearchSubStr( keywork,len,"da4 dian3 feng1",strlen("da4 dian3 feng1") ) )//大点风
		{
			if( gucPurifierWind<2 )gucPurifierWind++;
			save_signal_data( 1,JingHuaQiCode[gucPurifierWind+2],40 );
			save_preirbuf( JingHuaQiCode[gucPurifierWind+2],40 );
		}
		return 1;
	}
	sRet = SearchSubStr( keywork,len,"lian2",5);//窗帘
	if( sRet )
	{
		if(SearchSubStr( keywork,len,"da3 kai1 suo3 you3",18) )
		{
			all_device_operate( 4,1);//打开所有窗帘
			return 1;
		}else if(SearchSubStr( keywork,len,"guan1 bi4 suo3 you3",19) )
		{
			all_device_operate( 4,0 );//关闭所有窗帘
			return 1;
		}else if(SearchSubStr( keywork,len,"kai1",4) )
		{
			if( match_keywork( keywork,len,1) )
			{
				return 1;
			}
		}else if(SearchSubStr( keywork,len,"guan1",5) )
		{
			if( match_keywork( keywork,len,0) )
			{
				return 1;
			}
		}else if(SearchSubStr( keywork,len,"ting2",5) )
		{
			if( match_keywork( keywork,len,2) )
			{
				return 1;
			}
		}
	}
	sRet = SearchSubStr( keywork,len,"chuang1",7);//窗帘
	if( sRet )
	{
		if(SearchSubStr( keywork,len,"ting2",5) )
		{
			if( match_keywork( keywork,len,2) )
			{
				return 1;
			}
		}
	}
/////////////////////////////////////////////////////////////////////////棋云麻将机
#if( GATEWAY_TYPE==2 )
	sRet = SearchSubStr( keywork,len,"ma2 jiang1",10);//棋云麻将机
	if( sRet )
	{
		#if 0
		if(SearchSubStr( keywork,len,"kai1",4) )
		{
			if( match_keywork( keywork,len,1) )
			{
				user_soundplayer_play( TONE_ID_66 );
				//return 1;
			}
		}
		else if( SearchSubStr( keywork,len,"yao4",4))
		{
			if( match_keywork( "ma2 jiang1 ji1",14,1) )
			{
				user_soundplayer_play( TONE_ID_66 );
				//return 1;
			}
		}
		else if(SearchSubStr( keywork,len,"guan1",5) )
		{
			if( match_keywork( keywork,len,0) )
			{
				user_soundplayer_play( TONE_ID_67 );
				//return 1;//返回1 走离线
			}
		}
		#endif
		aiui_audio_stop();
		gucGetOutlineCmd  = 1;
		return 0;//返回0 走在线
	}
	//kai1 qi3 ma2 jiang1 ji1 >>>>>wo3 yao4 da3 ma2 jiang1,23<<<<<<
	sRet = SearchSubStr( keywork,len,"zhang1",6);//棋云麻将机
		if( sRet )
		{
			aiui_audio_stop();
			gucGetOutlineCmd  = 1;
			if(SearchSubStr( keywork,len,"qi1 shi2 er4",12) )
			{
				majhong_device_operate(19,MahjongCode[0]);
				user_soundplayer_play( TONE_ID_56 );
			}
			else if( SearchSubStr( keywork,len,"ba1 shi2 si4",strlen("ba1 shi2 si4")))
			{
				majhong_device_operate(19,MahjongCode[1]);
				user_soundplayer_play( TONE_ID_57 );
			}
			else if(SearchSubStr( keywork,len,"jiu3 shi2 liu4",strlen("jiu3 shi2 liu4")) )
			{
				majhong_device_operate(19,MahjongCode[2]);
				user_soundplayer_play( TONE_ID_58 );
			}
			else if(SearchSubStr( keywork,len,"yi1 bai3 ling2 ba1",strlen("yi1 bai3 ling2 ba1")) )
			{
				majhong_device_operate(19,MahjongCode[4]);
				user_soundplayer_play( TONE_ID_60 );
			}
			else if(SearchSubStr( keywork,len,"yi1 bai3 yi1 shi2 er4",strlen("yi1 bai3 yi1 shi2 er4")) )
			{
				majhong_device_operate(19,MahjongCode[5]);
				user_soundplayer_play( TONE_ID_61 );
			}
			else if(SearchSubStr( keywork,len,"yi1 bai3 yi1 shi2 liu4",strlen("yi1 bai3 yi1 shi2 liu4")) )
			{
				majhong_device_operate(19,MahjongCode[6]);
				user_soundplayer_play( TONE_ID_62 );
			}
			else if(SearchSubStr( keywork,len,"yi1 bai3 er4 shi2",strlen("yi1 bai3 er4 shi2")) )
			{
				majhong_device_operate(19,MahjongCode[7]);
				user_soundplayer_play( TONE_ID_63 );
			}
			else if(SearchSubStr( keywork,len,"yi1 bai3 san1 shi2 liu4",strlen("yi1 bai3 san1 shi2 liu4")) )
			{
				majhong_device_operate(19,MahjongCode[8]);
				user_soundplayer_play( TONE_ID_64 );
			}
			else if(SearchSubStr( keywork,len,"yi1 bai3 si4 shi2 si4",strlen("yi1 bai3 si4 shi2 si4")) )
			{
				majhong_device_operate(19,MahjongCode[9]);
				user_soundplayer_play( TONE_ID_65 );
			}
			else if(SearchSubStr( keywork,len,"yi1 bai3",strlen("yi1 bai3")) )
			{
				majhong_device_operate(19,MahjongCode[3]);
				user_soundplayer_play( TONE_ID_59 );
			}
			return 0;//返回0 走在线
		}
#endif
/////////////////////////////////////////////////////////////////////////棋云麻将机

	sRet = SearchSubStr( keywork,9,"da3 kai1 ",9);//打开
	if( sRet )
	{
		if( SearchSubStr( (keywork+9),(len-9),"suo3 you3 deng1",15 ) )
		{

			//if( get_node_cnt() )send_on_off_model( 49153,1 );

			//all_device_operate( 1,1);
			//all_device_operate( 2,1);
			//all_device_operate( 3,1);
			//all_device_operate( 5,1);
			//all_device_operate( 6,1);
			match_keywork1( (keywork+19),5,1);
			all_device_operate( DANHUO_SW1_TYPE,1);
			all_device_operate( DANHUO_SW2_TYPE,1);
			all_device_operate( DANHUO_SW3_TYPE,1);

			relay_control( POWERSTATE_1,1);
			sync_control_update( 1,1,1 );
			#if(GATEWAY_TYPE!=2)
			relay_control( POWERSTATE_2,1);
			sync_control_update( 1,2,1 );
			#endif
			//match_keywork( tempStr,5,1);

			return 1;
		}else if( SearchSubStr( (keywork+9),(len-9),"dian4 shi4",10 ) )
		{
			return 0;
		}else
		{
			if( match_keywork( keywork,len,1) )
			{
				return 1;
			}
		}
		return 0;
	}
	sRet = SearchSubStr( keywork,10,"guan1 bi4 ",10);//关闭
	if( sRet )
	{
		if( SearchSubStr( (keywork+10),(len-10),"suo3 you3 deng1",15 ) )
		{

			//if( get_node_cnt() )send_on_off_model( 49153,0 );

			//all_device_operate( 1,0);
			//all_device_operate( 2,0);
			//all_device_operate( 3,0);
			//all_device_operate( 5,0);
			//all_device_operate( 6,0);
			match_keywork1( "deng1",5,0);
			all_device_operate( DANHUO_SW1_TYPE,0);
			all_device_operate( DANHUO_SW2_TYPE,0);
			all_device_operate( DANHUO_SW3_TYPE,0);

			relay_control( POWERSTATE_1,0);
			sync_control_update( 1,1,0 );
			#if(GATEWAY_TYPE!=2)
			relay_control( POWERSTATE_2,0);
			sync_control_update( 1,2,0 );
			#endif

			return 1;
		}else if( SearchSubStr( (keywork+9),(len-9),"dian4 shi4",10 ) )
		{
			return 0;
		}

		else
		{
			if( match_keywork( keywork,len,0) )
			{
				return 1;
			}
		}
		return 0;
	}

	sRet = SearchSubStr( keywork,len,"kai1 deng1",10);//开灯
	if( sRet )
	{
		if( get_node_cnt() )send_on_off_model( 49153,1 );
		all_device_operate( DANHUO_SW1_TYPE,1);
		all_device_operate( DANHUO_SW2_TYPE,1);
		all_device_operate( DANHUO_SW3_TYPE,1);
		relay_control( POWERSTATE_1,1);
		sync_control_update( 1,1,1 );
		#if(GATEWAY_TYPE!=2)
		relay_control( POWERSTATE_2,1);
		sync_control_update( 1,2,1 );
		#endif
		return 1;
	}


	sRet = SearchSubStr( keywork,len,"guan1 deng1",11);//关灯
	if( sRet )
	{
		if( get_node_cnt() )send_on_off_model( 49153,0 );
		all_device_operate( DANHUO_SW1_TYPE,0);
		all_device_operate( DANHUO_SW2_TYPE,0);
		all_device_operate( DANHUO_SW3_TYPE,0);
		relay_control( POWERSTATE_1,0);
		sync_control_update( 1,1,0 );
		#if(GATEWAY_TYPE!=2)
		relay_control( POWERSTATE_2,0);
		sync_control_update( 1,2,0 );
		#endif
		return 1;
	}
	if( SearchSubStr( keywork,len,"deng1",5) )
	{
		if( SearchSubStr( keywork,len,"kai1 yi1 xia4",strlen("kai1 yi1 xia4") ) )//开一下灯
		{
			if( get_node_cnt() )send_on_off_model( 49153,1 );
			all_device_operate( DANHUO_SW1_TYPE,1);
			all_device_operate( DANHUO_SW2_TYPE,1);
			all_device_operate( DANHUO_SW3_TYPE,1);

			relay_control( POWERSTATE_1,1);
			sync_control_update( 1,1,1 );
			#if(GATEWAY_TYPE!=2)
			relay_control( POWERSTATE_2,1);
			sync_control_update( 1,2,1 );
			#endif
			return 1;
		}else if( SearchSubStr( keywork,len,"guan1 yi1 xia4",strlen("guan1 yi1 xia4") ) )//关一下灯
		{
			if( get_node_cnt() )send_on_off_model( 49153,0 );
			all_device_operate( DANHUO_SW1_TYPE,0);
			all_device_operate( DANHUO_SW2_TYPE,0);
			all_device_operate( DANHUO_SW3_TYPE,0);

			relay_control( POWERSTATE_1,0);
			sync_control_update( 1,1,0 );
			#if(GATEWAY_TYPE!=2)
			relay_control( POWERSTATE_2,0);
			sync_control_update( 1,2,0 );
			#endif
			return 1;
		}
	}
	return 0;
}

void open_all(void)
{
#if(GATEWAY_TYPE!=2)
	//set_scene_execute();
#endif
        replay_gateway_lock_status(6);
	//if( get_node_cnt() )
	//send_on_off_model( 49153,1 );
        match_keywork1( "deng1",5,1);
	//all_device_operate( 1,1);
	//all_device_operate( 2,1);
	//all_device_operate( 3,1);
	//all_device_operate( 5,1);
	//all_device_operate( 6,1);
	



	all_device_operate( DANHUO_SW1_TYPE,1);
	all_device_operate( DANHUO_SW2_TYPE,1);
	all_device_operate( DANHUO_SW3_TYPE,1);

	relay_control( POWERSTATE_1,1);
	sync_control_update( 1,1,1 );
#if(GATEWAY_TYPE!=2)
	relay_control( POWERSTATE_2,1);
	sync_control_update( 1,2,1 );
#endif

}

void closed_all(void)
{
#if(GATEWAY_TYPE!=2)
	//set_scene_execute();
#endif
	//if( get_node_cnt() )
	//send_on_off_model( 49153,0 );
    replay_gateway_lock_status(7);
    match_keywork1("deng1",5,0);
	//all_device_operate( 1,0);
	//all_device_operate( 2,0);
	//all_device_operate( 3,0);
	//all_device_operate( 5,0);
	//all_device_operate( 6,0);
	


	all_device_operate( DANHUO_SW1_TYPE,0);
	all_device_operate( DANHUO_SW2_TYPE,0);
	all_device_operate( DANHUO_SW3_TYPE,0);

	relay_control( POWERSTATE_1,0);
	sync_control_update( 1,1,0 );
#if(GATEWAY_TYPE!=2)
	relay_control( POWERSTATE_2,0);
	sync_control_update( 1,2,0 );
#endif

}



