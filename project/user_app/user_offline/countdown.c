/*
 * countdown.c
 *
 *  Created on: 2023年4月10日
 *      Author: Administrator
 */
#include "user_offline.h"
#include "net/HTTPClient/HTTPCUsr_api.h"
#include "cjson/cJSON.h"

#define countdownUlr "https://newhotel.lj-smarthome.com/api/open/find_device_time?id="


/*
//uint8_t gucLockGateway = 0;

uint32_t CountdownTime = 0xffffffff;
uint32_t CurrentTime = 0;
char requst_countdown_info(void)
{
	uint16_t listIdx=0,listItem = 0;

	if( get_ota_status() )
	{
		return -1;
	}
	HTTPParameters *http_param = (HTTPParameters *)psram_malloc(sizeof(HTTPParameters));
	if (http_param == NULL)
	{
		return -1;
	}
	sprintf( http_param->Uri,"%s%s",countdownUlr,gateway_mac_address() );

	http_param->HttpVerb = VerbGet;
    http_param->nTimeout = 10;
    http_param->AuthType=AuthSchemaNone;
    http_param->Flags=0;
    http_param->pData=NULL;
    http_param->pLength=0;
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

	uint8_t *buf=psram_malloc(1024);
	if( buf==NULL )
	{
		HTTPC_close(http_param);
		psram_free(http_param);
		return -1;
	}
	memset(buf, 0, 1024);

  	if( (http_client.TotalResponseBodyLength!=0)||(http_client.HttpFlags&HTTP_CLIENT_FLAG_CHUNKED) )
  	{
  		uint16_t received = 0,saveIdx = 0;
  		int ret = 0;
  		while(1)
  		{
			ret =  HTTPC_read(http_param,&buf[saveIdx],(1024-saveIdx),&received);
			if( (ret==HTTP_CLIENT_SUCCESS)||( ret==HTTP_CLIENT_EOS ) )
			{
				saveIdx += received;
				if( ret==HTTP_CLIENT_EOS )
				{
					cJSON *msg_root = msg_root= cJSON_Parse(buf);
					if( msg_root!=NULL )
					{
						cJSON *data_json = cJSON_GetObjectItem(msg_root,"data");
						if( data_json!=NULL )
						{
							cJSON *time_json = cJSON_GetObjectItem(data_json,"longDatetime");
							if( time_json!=NULL )
							{
								printf("time ...%d\n",time_json->valueint);
								if( time_json->valueint > 0)
								{
									CountdownTime  = time_json->valueint ;
									CurrentTime = OS_TicksToSecs( OS_GetTicks() ) ;
								}else
								{
									CountdownTime = 0;
								}
							}
						}
						cJSON_Delete(msg_root);
					}
					break;
				}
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


void countdown_process(void)
{

}

*/
