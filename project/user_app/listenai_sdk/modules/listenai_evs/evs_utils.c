/*
 * @Description:
 * @Author: liangzhu
 * @Date: 2020-06-18 14:24:42
 */
#include "evs_utils.h"

#include "driver/chip/system_chip.h"
#include <stdlib.h>
#include "sys/sys_heap.h"
//#include "evs_log.h"

int g_log_lev = 0;

void *evs_malloc(unsigned int size)
{
#ifdef __CONFIG_PSRAM_EVS
	return psram_malloc(size);
#else
	return malloc(size);
#endif
}
void *evs_calloc(unsigned int num, unsigned int size)
{
#ifdef __CONFIG_PSRAM_EVS
	return psram_calloc(num, size);
#else
	return calloc(num, size);
#endif
}

void evs_free(void *ptr)
{
#ifdef __CONFIG_PSRAM_EVS
	if(ptr!=NULL)
		return psram_free(ptr);
#else
	if(ptr!=NULL)
		return free(ptr);
#endif
}
