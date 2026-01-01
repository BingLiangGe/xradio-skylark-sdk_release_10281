/*
 * user_ota.c
 *
 *  Created on: 2023年2月23日
 *      Author: Administrator
 */
#include "user_common.h"
#include "ota/ota.h"
#include "net/HTTPClient/HTTPCUsr_api.h"
#include "mbedtls/mbedtls.h"

#define OTA_LOG LISTEN_LOG
#define OTA_LOGE LISTEN_LOGE
#define OTA_LOGD LISTEN_LOGD
#define OTA_APP_ASSERT LISTEN_APP_ASSERT

char *pUrl = NULL;
uint8_t gucOtaStatus = 0;
static OS_Thread_t ota_thread_handle;

u8 get_ota_status(void)
{
	return gucOtaStatus ;
}

int evs_xr872_ota_http(char *url)
{
	uint32_t *verify_value;
	ota_verify_t verify_type;
	ota_verify_data_t verify_data;
	//OTA_APP_ASSERT(url, "[evs_xr872_ota_http]url == NULL\n");
	printf("ota get....\n");
	if (ota_get_image(OTA_PROTOCOL_HTTP, url) != OTA_STATUS_OK) {
		printf("ota get fail\n");
		return -1;
	}
	printf("ota verify data....\n");
	if (ota_get_verify_data(&verify_data) != OTA_STATUS_OK) {
		verify_type = OTA_VERIFY_NONE;
		verify_value = NULL;
	} else {
		verify_type = verify_data.ov_type;
		verify_value = (uint32_t *)(verify_data.ov_data);
	}
	printf("ota verify image....\n");
	if (ota_verify_image(verify_type, verify_value) != OTA_STATUS_OK) {
		printf("ota verify image fail...\n");
		return -1;
	}
	printf("ota finishi....\n");
	user_soundplayer_play( TONE_ID_11 );
	OS_MSleep(2000);
	ota_reboot();
	return 0;
}

//char *oatUrl = "https://file.lj-smarthome.com/iot/99cf0e92650c439a842fa1f91831c3e5.img";

void user_ota_thread(void *arg)
{
	uint8_t playTime = 12 ;
	//user_soundplayer_stop();
	OS_MSleep(100);
	user_soundplayer_play( TONE_ID_9 );
	while( playTime-- )
	{
		OS_MSleep(1000);
		if( get_play_status() )
		{
			break;
		}
	}

	evs_xr872_ota_http( pUrl );
	gucOtaStatus = 0;
	if( pUrl!=NULL )
	{
		free(pUrl);
		pUrl = NULL;
	}
	OS_ThreadDelete( &ota_thread_handle );

}
void user_ota_init(char *url)
{
	if( gucOtaStatus )
	{
		return ;
	}
	gucOtaStatus = 1;
	if( pUrl!=NULL )
	{
		free(pUrl);
		pUrl = NULL;
	}
	u16 len = 0;
	len = strlen(url);
	pUrl = (char *)malloc(len+4);
	memset( pUrl,0,(len+4) );
	memcpy(pUrl,url,len);
	OS_ThreadCreate( &ota_thread_handle,"user_ota_thread",user_ota_thread,NULL,4,4096 );
}

void test_ota(void)
{
	//evs_xr872_ota_http(oatUrl);


	//httpc_demo_download("http://nginx.org", 0);
	//httpc_demo_download("https://api.lj-smarthome.com/device/device/iot/findMasterDevice?deviceName=7089f500011a", 0);
	//request_findMasterDevice_info();
	//evs_xr872_ota_http(oatUrl);
	/*
	if( gucOtaStatus )
	{
		return ;
	}
	gucOtaStatus = 1;
	printf("url->%s\n",oatUrl);
	if( ota_update_http_init(oatUrl)==OTA_STATUS_OK )
	{
		printf("ota update http init sus..\n");
	}else
	{
		printf("ota update http init fail..\n");
		return ;
	}
	if(ota_update_http_get(rBuf, 1024,&rSize, "123")==OTA_STATUS_OK)
	{
		printf("oat http get suc.%d\n",rSize);
	}else
	{
		printf("oat http get fail.\n");
	}
	evs_xr872_ota_http(oatUrl);
	gucOtaStatus = 0;
	*/
}


