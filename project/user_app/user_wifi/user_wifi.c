/*
 * user_wiif.c
 *
 *  Created on: 2022年12月14日
 *      Author: Administrator
 */
#include "user_wifi.h"
#include "net/wlan/wlan.h"
#include "net/wlan/wlan_defs.h"
#include "net/udhcp/usr_dhcpd.h"
#include "common/framework/net_ctrl.h"

#define _ABS_(x) ((x) >= 0 ? (x) : (-x))


#define SSID_KEY	"ssid"
#define PASS_KEY	"pass"

char *pSsid = NULL;
char *pPass = NULL;
uint8_t gucWifiConnectStatus = 0;
uint8_t gucWifiConfigStatus = 0;
uint16_t guiWifiConfigTime = 0;
uint16_t guiWifiEventTime  = 0;

uint8_t wifi_ssid = 0;
uint8_t wifi_level = 0;


static observer_base *net_ob;

char *get_wifi_name(void)
{
	if(pSsid)
		return pSsid;
	else
		NULL;
}

int wifi_connect(char *ssid, char *pwd)
{
	int ret;
	ret = net_switch_mode(WLAN_MODE_STA);
	ret = wlan_sta_set_autoconnect(1);
	wlan_sta_set((uint8_t *)ssid, strlen(ssid), (uint8_t *)pwd);
	ret=wlan_sta_enable();
	wlan_sta_scan_interval(10);
	wlan_sta_set_autoconnect(1);
	wlan_sta_connect();
	return ret;
}

void wifi_reconnect_nodisable(void)
{
	if( (pSsid!=NULL)&&(pPass!=NULL) )
	{
		wifi_connect( pSsid,pPass );
	}
}

void wifi_reconnect(char *ssid, char *pwd)
{
	printf("reconnect ssid->%s,pass->%s\n",ssid,pwd);
	wlan_sta_disable();
	OS_MSleep(300);
	wlan_sta_set((uint8_t *)ssid, strlen(ssid), (uint8_t *)pwd);
	wlan_sta_enable();
	wlan_sta_scan_interval(10);
	wlan_sta_set_autoconnect(1);
	wlan_sta_connect();
}

void wifi_reconnect_default( uint16_t delay)
{
	if( (pSsid!=NULL)&&(pPass!=NULL) )
	{
		uint8_t dly = 30 ;
		while( gucFlashOprateFlag )
		{
			OS_MSleep(100);
			dly--;
			if( dly==0 )break;
		}
		//printf("wifi_reconnect_default ssid->%s,pass->%s\n",pSsid,pPass);
		wlan_sta_disable();
		OS_MSleep(delay);
		wlan_sta_set((uint8_t *)pSsid, strlen(pSsid), (uint8_t *)pPass);
		wlan_sta_enable();
		wlan_sta_scan_interval(10);
		wlan_sta_set_autoconnect(1);
		wlan_sta_connect();
	}else
	{

	}
}



uint8_t gucGetPassFlag = 0;
void mesh_data_connect(char *ssid, char *pwd)
{
	if( pSsid==NULL )
	{
		pSsid = (char*)malloc(36);
	}
	if( pPass==NULL )
	{
		pPass = (char*)malloc(36);
	}
	memset( pSsid,0,36 );
	memset( pPass,0,36 );
	memcpy( pSsid,ssid,strlen(ssid) );
	memcpy( pPass,pwd,strlen(pwd) );
	wifi_reconnect( ssid,pwd );
	user_soundplayer_play( TONE_ID_15 );
	printf("reconnect ssid:%s,pass:%s\n",pSsid,pPass);
	gucWifiConfigStatus = 2;
	user_mqtt_disconnect();
	gucGetPassFlag = 1;
}
uint8_t gucPlayVioceWifiConnect = 0;
uint8_t gucDisplayLedFlag = 0;

void wifi_net_cb(uint32_t event, uint32_t data, void *arg)
{
	uint16_t type = EVENT_SUBTYPE(event);

	printf("wifi event type %d\n",type);
	switch (type) {
		case NET_CTRL_MSG_WLAN_CONNECTED:
		{
			printf("wifi connect.\n");

			gucWifiConnectStatus = 1;
			gucGetPassFlag = 0;
			if( gucWifiConfigStatus>1 )
			{
				printf("stop................\n");
				stop_wifi_config();
				gucWifiConfigStatus = 0;
				if( get_mqtt_connect_status() )
				{
					user_soundplayer_play( TONE_ID_14 );
				}else
				{
					gucPlayVioceWifiConnect = 1;
				}

				if( get_node_cnt()==0 )
				{
					send_clear_mesh_node();
					OS_MSleep(100);
					send_gateway_reset();
				}

				if( pSsid!=NULL )
				{
					if( write_key( SSID_KEY,(u8*)pSsid,strlen(pSsid) )==0 )
					{
						 write_key( SSID_KEY,(u8*)pSsid,strlen(pSsid) );
					}
				}
				if( pPass!=NULL )
				{
					if( write_key( PASS_KEY,(u8*)pPass,strlen(pPass) )==0 )
					{
						write_key( SSID_KEY,(u8*)pSsid,strlen(pSsid) );
					}
				}

				display_state_led(3,1);
			}else
			{
				user_mqtt_disconnect();
			}
			if( gucDisplayLedFlag==0 )
			{
				display_state_led(3,1);
				gucDisplayLedFlag = 1;
			}
			break;
		}
		case NET_CTRL_MSG_NETWORK_UP:
		{
			gucWifiConnectStatus = 1;
			break;
		}
		case NET_CTRL_MSG_WLAN_DISCONNECTED:
		{
			if( gucWifiConfigStatus==0 )
			{
				//wifi_reconnect_nodisable();
				wlan_sta_connect();
			}else
			{
				//wifi_reconnect_default( 200 );
			}
			gucWifiConnectStatus = 0;
			break;
		}
		case NET_CTRL_MSG_WLAN_SCAN_SUCCESS:
		{
			/*if( (gucWifiConfigStatus!=1) && (pSsid!=NULL)&&(pPass!=NULL) )
			{
				wifi_connect( (char*)pSsid,(char*)pPass);
			}*/
			wlan_sta_connect();

			break;
		}
		case NET_CTRL_MSG_WLAN_SCAN_FAILED:break;

		case NET_CTRL_MSG_WLAN_4WAY_HANDSHAKE_FAILED:;
		case NET_CTRL_MSG_WLAN_CONNECT_FAILED:
		{
			gucWifiConnectStatus = 0;
			if( gucGetPassFlag )
			{
				user_soundplayer_play( TONE_ID_20 );
				gucGetPassFlag = 0;
			}
			break;
		}
		case NET_CTRL_MSG_CONNECTION_LOSS:
		{
			//wifi_connect(wlan_param.ssid,wlan_param.passphrase);
			if( gucWifiConfigStatus==0 )
			{
				//wifi_reconnect_nodisable();
				wlan_sta_connect();
			}
			break;
		}
		case NET_CTRL_MSG_NETWORK_DOWN:break;
		default:break;
	}
}

char wifi_connect_status(void)
{
	return gucWifiConnectStatus ;
}
uint8_t wifi_config_status(void)
{
	return gucWifiConfigStatus ;

}

void user_config_wifi(void)
{
	ble_reset();
	OS_MSleep(2500);
	start_wifi_config();
	wlan_sta_disconnect();
	gucWifiConfigStatus = 1;
	guiWifiConfigTime = get_user_timetick();
}
uint8_t setrfflag = 0;
void get_rf_power(void)
{
	if( setrfflag )return ;

	int ret = 0;
	wlan_ext_power_level_tab_get_t param_get;
	wlan_ext_power_level_tab_set_t param_set;

	param_get.PowerTabType = POWER_LEVEL_TAB_TYPE_CUR;
	ret = wlan_ext_request(g_wlan_netif, WLAN_EXT_CMD_GET_POWER_LEVEL_TAB, (int)(&param_get));
	if( ret==0 )
	{
		for( uint8_t z=0;z<11;z++ )
		{
			param_set.PowerTab[z] = 170 ;
		}
		ret = wlan_ext_request( g_wlan_netif, WLAN_EXT_CMD_SET_POWER_LEVEL_TAB, (int)(&param_set) );
		if( ret==0 )
		{
			 setrfflag = 1;
		}
	}
}


uint16_t guiApInfoTime = 0;
void wifi_config_process(void)
{
	if( gucWifiConfigStatus )
	{
		if( get_timetick_span(guiWifiConfigTime)>15000 )
		{
			gucWifiConfigStatus = 0;
			stop_wifi_config();
			ble_reset();
			wifi_reconnect_default( 200 );
		}
	}else if( gucWifiConnectStatus==0 )
	{
		if( get_timetick_span(guiWifiEventTime)>500 )
		{
			/*u8 ssid[32]={0};
			u8 pass[32]={0};
			uint8_t len=0;
			if( read_key( SSID_KEY,ssid,&len ) && read_key( PASS_KEY,pass,&len ) )
			{
				wifi_reconnect( (char*)ssid,(char*)pass );
			}*/
			if( gucWifiConfigStatus==0 )
			{
				wifi_reconnect_default( 200 );
			}
			guiWifiEventTime = get_user_timetick();
		}
	}
	if( get_timetick_span(guiApInfoTime)>1500 )
	{
		wlan_sta_states_t state;
		if ( wlan_sta_state(&state)==0 )
		{
			if( state==WLAN_STA_STATE_CONNECTED )
			{
				wlan_sta_ap_t *ap = malloc(sizeof(wlan_sta_ap_t));
				if( wlan_sta_ap_info(ap)==0 )
				{
				    wifi_ssid  = ap->rssi;
					wifi_level = _ABS_(ap->level);
					#if DEBUG_ENABLE
					printf("wlan sta get ap info ...%d.%d..%d,%d.....\n",ap->rssi,ap->level, wifi_connect_status(),get_mqtt_connect_status() );
					#endif
				}else
				{
					printf("ap info fail.\n");
				}
				free(ap);

			}else
			{
				printf("wifi is no connect...\n");
			}
		}else
		{
			printf("get wifi status fail...\n");
		}
		get_rf_power();
		guiApInfoTime = get_user_timetick();
	}
}

int wifimgr_init(void)
{
	net_ob = sys_callback_observer_create(CTRL_MSG_TYPE_NETWORK, NET_CTRL_MSG_ALL, wifi_net_cb, NULL);
	if (net_ob == NULL) {
		//WIFI_LOGD(TAG, "wifimgr create failed. because net_ob is null");
		return -1;
	}
	int ret = sys_ctrl_attach(net_ob);
	if (ret != 0) {
		//WIFI_LOGD(TAG, "wifimgr create failed. because sys_ctrl_attach code is %d", ret);
		return -1;
	}
	u8 ssid[32]={0};
	u8 pass[32]={0};
	u8 len;
	if( read_key( SSID_KEY,ssid,&len ) && read_key( PASS_KEY,pass,&len ) )
	{
		if( pSsid==NULL )
		{
			pSsid = (char*)malloc(36);
		}
		if( pPass==NULL )
		{
			pPass = (char*)malloc(36);
		}
		memset( pSsid,0,36 );
		memcpy( pSsid,ssid,strlen(ssid) );
		memset( pPass,0,36 );
		memcpy( pPass,pass,strlen(pass) );
		if( wifi_connect( (char*)ssid,(char*)pass)==0 )
		{
			printf("wifi connect ssid %s, pass %s\n",ssid,pass);
		}
	}
#if 0
	else
	{
		printf("\ndefault wifi:LJ\n");
		if( pSsid==NULL )
		{
			pSsid = (char*)malloc(36);
		}
		if( pPass==NULL )
		{
			pPass = (char*)malloc(36);
		}

		memset( pSsid,0,36 );
		memcpy( pSsid,"LJ",2 );
		memset( pPass,0,36 );
		memcpy( pPass,"12345678",8 );//
		if( wifi_connect( pSsid,pPass)==0 )
		{
			printf("default wifi connect pSsid %s, pPass %s\n",pSsid,pPass);
		}

	}
#endif
	return 0;
}

void delete_wifi_info(void)
{
	del_key(SSID_KEY);
	del_key(PASS_KEY);

	if( pSsid!=NULL )memset( pSsid,0,36 );
	if( pPass!=NULL )memset( pPass,0,36 );
}






#if 0

enum cmd_status cmd_rf_set_power_exec(char *cmd)
{
	int ret, cnt, i;
	int begin_rate, end_rate;
	int power_b = 0, power_gn = 0, power_mcs7 = 0;
	wlan_ext_power_level_tab_get_t param_get;
	wlan_ext_power_level_tab_set_t param_set;
	if (!strncmp("11b ",cmd,4)) {
		begin_rate = 0;
		end_rate = 1;
		cnt = cmd_sscanf(cmd + 4, "%d", &power_b);
		if (cnt != 1) {
			CMD_ERR("cnt %d\n", cnt);
			return CMD_STATUS_INVALID_ARG;
		}
	} else if (!strncmp("11gn ",cmd,5)) {
		begin_rate = 2;
		end_rate = 9;
		cnt = cmd_sscanf(cmd + 5, "%d", &power_gn);
		if (cnt != 1) {
			CMD_ERR("cnt %d\n", cnt);
			return CMD_STATUS_INVALID_ARG;
		}
	} else if (!strncmp("11n_mcs7 ",cmd,9)) {
		begin_rate = 10;
		end_rate = 10;
		cnt = cmd_sscanf(cmd + 9, "%d", &power_mcs7);
		if (cnt != 1) {
			CMD_ERR("cnt %d\n", cnt);
			return CMD_STATUS_INVALID_ARG;
		}
	} else if (!strncmp("all ",cmd, 4)) {
		begin_rate = 0;
		end_rate = 10;
		cnt = cmd_sscanf(cmd + 4, "%d %d %d",
			&power_b, &power_gn, &power_mcs7);
		if (cnt != 3) {
			CMD_ERR("cnt %d\n", cnt);
			return CMD_STATUS_INVALID_ARG;
		}
	} else {
		CMD_LOG(1, "Invalid params input!Should be [11b | 11gn | 11n_mcs7 | all] !\n");
		return -1;
	}

	param_get.PowerTabType = POWER_LEVEL_TAB_TYPE_CUR;
	ret = wlan_ext_request(g_wlan_netif, WLAN_EXT_CMD_GET_POWER_LEVEL_TAB, (int)(&param_get));
	if (ret == -2) {
		CMD_ERR("%s: command '%s' invalid arg\n", __func__, cmd);
		return CMD_STATUS_ACKED;
	} else if (ret == -1) {
		CMD_ERR("%s: command '%s' exec failed\n", __func__, cmd);
		return CMD_STATUS_ACKED;
	}

	for (i = begin_rate; i <= end_rate; i++) {
		if (i >= 0 && i < 2)
			param_get.PowerTab[i] = (power_b - 2) * 10 / 4;
		else if (i >= 2 && i < 10)
			param_get.PowerTab[i] = (power_gn - 2) * 10 / 4;
		else
			param_get.PowerTab[i] = (power_mcs7 - 2) * 10 / 4;
	}
	cmd_memcpy(param_set.PowerTab, param_get.PowerTab, POWER_LEVEL_TAB_USE_LENGTH * sizeof(uint16_t));
	ret = wlan_ext_request(g_wlan_netif, WLAN_EXT_CMD_SET_POWER_LEVEL_TAB, (int)(&param_set));
	if (ret == -2) {
		CMD_ERR("%s: command '%s' invalid arg\n", __func__, cmd);
		return CMD_STATUS_ACKED;
	} else if (ret == -1) {
		CMD_ERR("%s: command '%s' exec failed\n", __func__, cmd);
		return CMD_STATUS_ACKED;
	}
	CMD_LOG(1, "Set user power level:\n");
	for (i = 0; i < 11; i++) {
		CMD_LOG(1, "%s\t%d\n",rate_tab_name[i], (int)(param_set.PowerTab[i]*4/10+2));
	}

	return CMD_STATUS_ACKED;
}

#endif







