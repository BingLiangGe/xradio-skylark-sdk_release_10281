/*
 * net_key.c
 *
 *  Created on: 2022年12月28日
 *      Author: Administrator
 */
#include "user_flash.h"

#define KEY_MESH_NET_KEY "GWNK"

void get_net_key(uint8_t *netKey)
{
	u8 len=0;
	/*if( read_key(KEY_MESH_NET_KEY,netKey,&len) )
	{
		if( len==16 )
		{
			return;
		}
	}*/
	create_hex_random(netKey, 16);
	/*if( write_key( KEY_MESH_NET_KEY,netKey,16 )==0 )
	{
		write_key( KEY_MESH_NET_KEY,netKey,16 );
	}*/
}
