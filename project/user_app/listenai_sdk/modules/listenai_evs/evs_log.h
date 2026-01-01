/*
 * evs_log.h
 *
 *  Created on: 2023年1月31日
 *      Author: Administrator
 */

#ifndef PROJECT_USER_APP_LISTENAI_SDK_MODULES_LISTENAI_EVS_EVS_LOG_H_
#define PROJECT_USER_APP_LISTENAI_SDK_MODULES_LISTENAI_EVS_EVS_LOG_H_



#include <stdio.h>
#include "kernel/os/os_thread.h"
#include "listenai_common.h"
//#include "evs_time.h"

#ifndef  BLE_AWSS
#define BLE_AWSS 1
#endif

#ifndef AP_AWSS
#define AP_AWSS  0
#endif



#define LOG_VERBOSE_LEVEL 1
#define LOG_DEBUG_LEVEL 2
#define LOG_INFO_LEVEL 3
#define LOG_WARNING_LEVEL 4
#define LOG_ERROR_LEVEL 5
#define LOG_TEST_LEVEL  6

#ifndef LOG_DEFAULT_LEVEL
#define LOG_DEFAULT_LEVEL LOG_ERROR_LEVEL
#endif





extern int g_log_lev;


#define LOGT(TAG,format,...) \
	do{  \
		if (g_log_lev <= LOG_TEST_LEVEL) {                                     \
      		struct tm time;                                                                 \
      		evs_get_localtime_r(&time);                                                     \
					printf(CORE "[TEST]" "[%u-%02u-%02u %02u:%02u:%02u] [%s ##%d] " format ""CORC"\n",     \
					(time.tm_year + 1900), time.tm_mon + 1, time.tm_mday, time.tm_hour, \
					time.tm_min, time.tm_sec,TAG,__LINE__, ##__VA_ARGS__);                \
		}                                                                               \
	}while(0)\

#define LOGD(TAG, format, ...)                                                          \
	do {                                                                                \
		if (g_log_lev <= LOG_DEBUG_LEVEL) {                                     \
		 printf(CORD "[DEBUG][%s #%d][%d]"format ""CORC"\n",TAG,__LINE__,g_log_lev,## __VA_ARGS__);\
		}                                                                               \
	} while (0)

#define LOGE(TAG, format, ...)                                                          \
	do {                                                                                \
		if (g_log_lev <= LOG_ERROR_LEVEL) {                                     \
			printf(CORE "[ERR][%s #%d]"format ""CORC"\n",TAG,__LINE__,## __VA_ARGS__);\
		}                                                                               \
	} while (0)

#define LOGV(TAG, format, ...)                                                          \
	do {                                                                                \
		if (g_log_lev <= LOG_VERBOSE_LEVEL) {                                   \
			printf(CORV "[VERBOSE][%s #%d]"format ""CORC"\n",TAG,__LINE__,## __VA_ARGS__);\
		}                                                                               \
	} while (0)

#define LOGW(TAG, format, ...)                                                          \
	do {                                                                                \
		if (g_log_lev <= LOG_WARNING_LEVEL) {                                   \
			printf(CORW "[WARNING][%s #%d]"format ""CORC"\n",TAG,__LINE__,## __VA_ARGS__);\
		}                                                                               \
	} while (0)

#define LOGI(TAG, format, ...)                                                          \
	do {                                                                                \
		if (g_log_lev <= LOG_INFO_LEVEL) {                                      \
			printf(CORI "[INFO][%s #%d]"format ""CORC"\n",TAG,__LINE__,## __VA_ARGS__);\
		}                                                                               \
	} while (0)

#define LOGD_STACK(TAG, stack_size)                                                            \
	do {                                                                                       \
		UBaseType_t uxHighWaterMark;                                                           \
		uxHighWaterMark = uxTaskGetStackHighWaterMark(NULL);                                   \
		LOGD(TAG, "thread stack: %ld, uxHighWaterMark: %ld", stack_size, uxHighWaterMark * 4); \
	} while (0)

#endif /* PROJECT_USER_APP_LISTENAI_SDK_MODULES_LISTENAI_EVS_EVS_LOG_H_ */
