/*
 * mesh_node_delete.c
 *
 *  Created on: 2023年1月5日
 *      Author: Administrator
 */
#include "user_mesh.h"

//e8 ff 00 00 fe ff 02 00 09 00 80 49
void mesh_delete_node_byAddr(uint16_t addr)
{
	if( addr )
	{
		u8 save[16] = {0};
		save[0] = 1;
		save[3] = MQTT_DELETE_MSG;
		save[4] =  (u8)(addr>>8);
		save[5] =  (u8)addr;
		save[6] =  MESH_DELETE ;
		save[7] =  get_pId_byAddr( addr );
		InsertData(MeshSendBuf,save);
	}
}

void mesh_delete_node_byStrDid(char *didstr)
{
	u8 hexdid[8] = {0};
	u8 hexlen;
	u16 addr;

	AsciiStr2HexStr( (u8*)didstr,strlen(didstr), hexdid,&hexlen);
	addr = get_element_addr( hexdid,1);
	if( addr )
	{
		/*u8 save[16] = {0};
		save[0] = 1;
		save[3] = MQTT_DELETE_MSG;
		save[4] =  (u8)(addr>>8);
		save[5] =  (u8)addr;
		save[6] =  MESH_DELETE ;
		InsertData(MeshSendBuf,save);*/
		mesh_delete_node_byAddr(addr);
	}
}

