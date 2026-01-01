/*
 * @Description: 程序中工具集
 * @Author: liangzhu
 * @Date: 2020-06-18 14:24:42
 */

#ifndef LISTENAI_EVS_UTILS_H
#define LISTENAI_EVS_UTILS_H
#include <stdbool.h>

//#include "evs_event.h"

typedef enum {
	MEMP_TYPE_DEFAULT = 0,
	MEMP_TYPE_SOCKET,
	MEMP_TYPE_MAX  //不使用，计数用的
} evs_memp_type_e;


void *evs_malloc(unsigned int size);
void *evs_calloc(unsigned int num, unsigned int size);
void evs_free(void *ptr);

#endif /* LISTENAI_EVS_UTILS_H */
