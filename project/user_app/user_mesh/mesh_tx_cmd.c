/*
 * mesh_tx_cmd.c
 *
 *  Created on: 2022年12月15日
 *      Author: Administrator
 */

#include "user_mesh.h"

void clean_node_info(void)
{
	uint8_t cmd[4] =  {0xe9,0xff,0x06,0x00};
	mesh_uart_send( cmd,3);
}

void get_gateway_info(void)
{
	uint8_t cmd[4] =  {0xe9,0xff,0x10,0x00};
	mesh_uart_send( cmd,3);
}

void start_scan_node(void)
{
	uint8_t cmd[4] =  {0xe9,0xff,0x00,0x00};
	mesh_uart_send( cmd,3);
}

void stop_scan_node(void)
{
	uint8_t cmd[4] =  {0xe9,0xff,0x01,0x00};
	mesh_uart_send( cmd,3);
}

void start_provision_node(uint8_t *nodeMac)
{
	//e9 ff + 08 + mac(6 bytes)。large end
	uint8_t cmd[12] =  {0xe9,0xff,0x08,0x00};
	memcpy( &cmd[3],nodeMac,9 );
	mesh_uart_send( cmd,9);
}

void seek_node_list(void)
{
	uint8_t cmd[4] =  {0xe9,0xff,0x0c,0x00};
	mesh_uart_send( cmd,3);
}

void set_pro_interna(void)
{
	//e9 ff + 09 + pro_net_info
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

}

void provision_node(void)
{
	//e9 ff+0a+ pro_net_info。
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
}

void start_wifi_config(void)
{
	uint8_t cmd[16] = {0xe9, 0xff, 0x20, 0x63, 0x38, 0x36, 0x65, 0x61, 0x32, 0x31, 0x33, 0x66, 0x35, 0x61, 0x33 };
	memcpy( &cmd[3],gateway_mac_address(),12);
	mesh_uart_send( cmd,15);
	//printf("start_wifi_config:%s\n",gateway_mac_address());
}
void stop_wifi_config(void)
{
	//uart2 send->e9 ff 22 7b 22 63 6f 64 65 22 3a 22 75 73 65 72 5f 63 6f 64 65 22 2c 22 73 74 61 74 75 73 22 3a 30 2c 22 64 61 74 61 22 3a 22 31 31 37 32 31 35 22 7d
	//uart2 send->e9 ff 22 7b 22 63 6f 64 65 22 3a 22 61 75 74 68 22 2c 22 73 74 61 74 75 73 22 3a 30 7d
	//uart2 send->e9 ff 21
	uint8_t cmd0[52]={0xe9,0xff,0x22,0x7b,0x22,0x63,0x6f,0x64,0x65,0x22,\
					  0x3a,0x22,0x75,0x73,0x65,0x72,0x5f,0x63,0x6f,0x64,\
					  0x65,0x22,0x2c,0x22,0x73,0x74,0x61,0x74,0x75,0x73,\
					  0x22,0x3a,0x30,0x2c,0x22,0x64,0x61,0x74,0x61,0x22,\
					  0x3a,0x22,0x31,0x31,0x37,0x32,0x31,0x35,0x22,0x7d};

	uint8_t cmd1[32]={0xe9,0xff,0x22,0x7b,0x22,0x63,0x6f,0x64,0x65,0x22,\
					  0x3a,0x22,0x61,0x75,0x74,0x68,0x22,0x2c,0x22,0x73,\
					  0x74,0x61,0x74,0x75,0x73,0x22,0x3a,0x30,0x7d };
	uint8_t cmd2[4] ={0xe9,0xff,0x21};

	uint8_t temp = 0;
	temp = (uint8_t)rand();
	cmd0[42] = (temp%10)+0x30;
	temp = (uint8_t)rand();
	cmd0[43] = (temp%10)+0x30;
	temp = (uint8_t)rand();
	cmd0[44] = (temp%10)+0x30;
	temp = (uint8_t)rand();
	cmd0[45] = (temp%10)+0x30;
	temp = (uint8_t)rand();
	cmd0[46] = (temp%10)+0x30;
	temp = (uint8_t)rand();
	cmd0[47] = (temp%10)+0x30;
	mesh_uart_send( cmd0,50);
	OS_MSleep(30);
	mesh_uart_send( cmd1,29);
	OS_MSleep(30);
	mesh_uart_send( cmd2,3);
}




















