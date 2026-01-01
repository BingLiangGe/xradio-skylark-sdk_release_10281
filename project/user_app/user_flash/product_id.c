/*
 * product_id.c
 *
 *  Created on: 2023年1月2日
 *      Author: Administrator
 */
#include "user_flash.h"
#include "string.h"

/*
1000000100  触屏网关 3326 MASTER
1000000200  语音主控 6012 MASTER
213350486  语音网关面板 872 MASTER

9337712  一路开关 MESH
10815884  两路开关 MESH
10124504  三路开关 MESH
10623229  窗帘 MESH
11334373  灯带 MESH
13299841  彩灯 MESH
16435185  868控制器 MESH
4000000100  插座 MESH
4000000200  三路场景面板 MESH
4000000700  智能床 MESH
4000000900  插电取卡 MESH

3000000100  窗帘 RF
3000000200  灯 RF
3000000300  卷帘 RF
3000000400  百叶窗 RF
3000000500  晾衣架 RF
3000000900  868晾衣架 RF

2000000100  空调 IR
2000000200  风扇 IR
2000000300  电视 IR
2000000400  投影仪 IR
2000000500  空气净化器 IR
2000000600  机顶盒 IR
2000000700  灯 IR
2000000800  功放 IR
2000000900  新风机 IR
*/
//16435185
const char productId[35][12] =
{
	"213350486", //872网关
	"9337712", //一路开关 MESH
	"10815884",//两路开关 MESH
	"10124504",//  三路开关 MESH
	"10623229",//  窗帘 MESH
	"11334373",//  灯带 MESH
	"13299841",//  彩灯 MESH
	"16435185",//  868控制器 MESH
	"9337717",//  插座 MESH
	"13093133",//  三路场景面板 MESH
	"10618542",//  智能床 MESH
	"10724821",//  插电取卡 MESH
	"17002956",//单火 一路开关mesh
	"17002962",//单火 二路开关mesh
	"17002943",//单火 三路开关mesh
	"16208090",//中央新风
	"10684722",//流水灯
	"9337719",	// 大门锁
	"9337720", //房间锁
	"93377211",  //  麻将机
	"3000000100",//  窗帘 RF
	"3000000200",//  灯 RF
	"3000000300",//  卷帘 RF
	"3000000400",//  百叶窗 RF
	"3000000500",//  晾衣架 RF
	"3000000900",//  868晾衣架 RF
	"2000000100",//  空调 IR
	"2000000200",//  风扇 IR
	"2000000300",//  电视 IR
	"2000000400",//  投影仪 IR
	"2000000500",//  空气净化器 IR
	"2000000600",//  机顶盒 IR
	"2000000700",//  灯 IR
	"2000000800",//  功放 IR
	"2000000900",//  新风机 IR
};


void get_product_string(u8 productType, char *proIdStr)
{
	u8 len=0;
	if( productType==0xFF )
	{
		*(proIdStr+0) = 0 ;
		return;
	}
	len = strlen( (char*)productId[productType]);
	memcpy( proIdStr,productId[productType],len );
	*(proIdStr+len) = 0 ;
}
u8 get_product_type( char *proIdStr )
{
	u8 len;
	u16 item;

	len = strlen(proIdStr);
	item = sizeof(productId);
	item /= 12;
	for( u8 i=0;i<item;i++ )
	{
		if( SearchSubStr( (u8*)productId[i], 12,(u8*)proIdStr,len) )
		{
			return i;
		}
	}
	return 0xff;
}

u8 get_product_type_u32( u32 proId )
{
	char prostr[12] ={0};
	NumberToStr(proId,(u8*)prostr);
	return get_product_type( prostr );
}


u8 get_node_element_cnt(u32 proId)
{
	char prostr[12] ={0};
	u8 type,cnt = 1;
	NumberToStr(proId,(u8*)prostr);
	type = get_product_type( prostr );
	switch( type )
	{
		case 1:cnt=1;break;
		case 2:cnt=2;break;
		case 3:cnt=3;break;
		case 9:cnt=3;break;
		case 12:cnt=1;break;
		case 13:cnt=2;break;
		case 14:cnt=3;break;
		default:break;
	}
	return cnt;
}





