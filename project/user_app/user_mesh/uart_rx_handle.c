/*
 * uart_rx_handle.c
 *
 *  Created on: 2022年12月15日
 *      Author: Administrator
 */
#include "user_mesh.h"
#include "cjson/cJSON.h"





char gateway_info(uint8_t *dat, uint8_t *headIdx)
{
	//91+99+uuid(16 bytes)+mac(6 bytes)。
	if( *(dat+0)==0x91 && *(dat+1)==0x99 )
	{
		*headIdx += 24;
		return 1;
	}
	return 0;
}


char mesh_node_info(uint8_t *dat, uint8_t *headIdx)
{
	//91 8b + provision_flag+ pro_net_info
	/*
	pro_net_info 为 25 字节的 provision data
	typedef struct{
		u8 net_work_key[16]; //network key
		u16 key_index; //network key index
		union
		{
			mesh_ctl_fri_update_flag_t prov_flags;
			u8 flags; // iv update flag
		};
		u8 iv_index[4]; // iv index
		u16 unicast_address;
	}provison_net_info_str;
	*/
	if( *(dat+0)==0x91 && *(dat+1)==0x8b )
	{
		*headIdx += 28;
		return 1;
	}
	return 0;
}

char mesh_node_element_cnt(uint8_t *dat, uint8_t *headIdx)
{
	//91+8c+ total element
	if( *(dat+0)==0x91 && *(dat+1)==0x8c )
	{
		*headIdx += 3;
		return 1;
	}
	return 0;
}

char provison_unicast_address(uint8_t *dat, uint8_t *headIdx)
{
	//91 80+unicast address
	return 0;
}

char get_wifi_info(uint8_t *dat, uint8_t dataLen)
{
	if( *(dat+0)==0x91 && *(dat+1)==0xe0 )
	{
		cJSON *msg_root = NULL;
		cJSON *data_json = NULL;

		msg_root= cJSON_Parse( (char *)(dat+2));
		if( msg_root != NULL )
		{
			data_json=cJSON_GetObjectItem(msg_root, "data");
			//int array_size =cJSON_GetArraySize(data_json);
			//for(int i=0;i<array_size;i++)
			//{
			//   printf("data item: %s\n",cJSON_GetArrayItem(data_json,i)->valuestring);
			//}
			mesh_data_connect( cJSON_GetArrayItem(data_json,0)->valuestring,cJSON_GetArrayItem(data_json,1)->valuestring );
		}
		printf( "%s\n",(dat+2) );
		return 1;
	}
	return 0;
}





