/*
 * user_time.c
 *
 *  Created on: 2023年3月2日
 *      Author: Administrator
 */

#include "user_common.h"


long long gulTimestamp = 0;
uint32_t initTimeTick = 0;
void user_set_timestamp( long long timestamp )
{
	gulTimestamp = timestamp ;
	initTimeTick = OS_TicksToMSecs(OS_GetTicks());
}

long long user_get_timestamp()
{
	long long t = 0;
	t =  ( OS_TicksToMSecs(OS_GetTicks())-initTimeTick );
	t /= 1000;
	t += (gulTimestamp/1000) ;
	return t ;
}

long long user_get_mtimestamp()
{
	long long t = 0;
	t = gulTimestamp;
	t +=  ( OS_TicksToMSecs(OS_GetTicks())-initTimeTick );
	return t ;
}

/*
uint16_t guitestTimetime = 0;
void testTimeProcess(void)
{
	if( get_timetick_span(guitestTimetime)>100 )
	{
		guitestTimetime = get_user_timetick();

		long long tt = 0;
		tt = user_get_mtimestamp();
		printf("<<%x%08x>>\n",(uint32_t)(tt>>32),(uint32_t)(tt>>0));

	}
}
*/


