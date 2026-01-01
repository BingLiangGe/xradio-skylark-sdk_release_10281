/*
 * listenai_common.h
 *
 *  Created on: 2023年2月1日
 *      Author: Administrator
 */

#ifndef PROJECT_USER_APP_LISTENAI_SDK_LISTENAI_COMMON_H_
#define PROJECT_USER_APP_LISTENAI_SDK_LISTENAI_COMMON_H_


#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <stdlib.h>
#include "kernel/os/os.h"
#if (__CONFIG_OS_FREERTOS_VER == 80203)
#include "kernel/FreeRTOS/FreeRTOSv8.2.3/FreeRTOS.h"
#include "kernel/FreeRTOS/FreeRTOSv8.2.3/event_groups.h"
#include "kernel/FreeRTOS/FreeRTOSv8.2.3/queue.h"
#elif (__CONFIG_OS_FREERTOS_VER == 100201)
#include "kernel/FreeRTOS/FreeRTOSv10.2.1/FreeRTOS.h"
#include "kernel/FreeRTOS/FreeRTOSv10.2.1/event_groups.h"
#include "kernel/FreeRTOS/FreeRTOSv10.2.1/queue.h"
#include "kernel/FreeRTOS/FreeRTOSv10.2.1/task.h"
#endif

#define BIT(NB) (1 << (NB))
#define BITS(HB, LB) ((2 << (HB)) - (1 << (LB)))

#define LISTEN_LOG_LEVEL_NONE 0
#define LISTEN_LOG_LEVEL_ERROR 1
#define LISTEN_LOG_LEVEL_WARN 2
#define LISTEN_LOG_LEVEL_INFO 3
#define LISTEN_LOG_LEVEL_DEBUG 4
#define LISTEN_LOG_LEVEL_VERBOSE 5
#ifndef LISTEN_LOG_LEVEL
#define LISTEN_LOG_LEVEL LISTEN_LOG_LEVEL_ERROR //LISTEN_LOG_LEVEL_ERROR //LISTEN_LOG_LEVEL_ERROR //LISTEN_LOG_LEVEL_NONE//LISTEN_LOG_LEVEL_INFO
#endif

#define CORC "\033[0m"
#define CORE "\033[1;31m"        // red(high light)
#define CORW "\033[1;33m"        // purple(high light)
#define CORI "\033[0m"  			  // yellow
#define CORD "\033[1;33m"  			 // dark green
#define CORV "\033[1;34m"  			 // blue
#define CORN "\033[1;33m"        // green
#define CORT "\033[1;32m"        // green

#define LISTEN_LOG(fmt, ...) printf("[%s]"CORE"[%d]"CORC fmt,__FUNCTION__,__LINE__, ##__VA_ARGS__)

#define LISTEN_LOGE(fmt, ...)                                            \
	do {                                                                 \
		if (LISTEN_LOG_LEVEL >= LISTEN_LOG_LEVEL_ERROR) {                \
			LISTEN_LOG("\n" CORE "[E]" fmt "" CORC "\n", ##__VA_ARGS__); \
		}                                                                \
	} while (0)
#define LISTEN_LOGW(fmt, ...)                                            \
	do {                                                                 \
		if (LISTEN_LOG_LEVEL >= LISTEN_LOG_LEVEL_WARN) {                 \
			LISTEN_LOG("\n" CORW "[W]" fmt "" CORC "\n", ##__VA_ARGS__); \
		}                                                                \
	} while (0)
#define LISTEN_LOGI(fmt, ...)                                            \
	do {                                                                 \
		if (LISTEN_LOG_LEVEL >= LISTEN_LOG_LEVEL_INFO) {                 \
			LISTEN_LOG("\n" CORI "[I]" fmt "" CORC "\n", ##__VA_ARGS__); \
		}                                                                \
	} while (0)
#define LISTEN_LOGD(fmt, ...)                                            \
	do {                                                                 \
		if (LISTEN_LOG_LEVEL >= LISTEN_LOG_LEVEL_DEBUG) {                \
			LISTEN_LOG("\n" CORD "[D]" fmt "" CORC "\n", ##__VA_ARGS__); \
		}                                                                \
	} while (0)
#define LISTEN_LOGV(fmt, ...)                                            \
	do {                                                                 \
		if (LISTEN_LOG_LEVEL >= LISTEN_LOG_LEVEL_VERBOSE) {              \
			LISTEN_LOG("\n" CORV "[V]" fmt "" CORC "\n", ##__VA_ARGS__); \
		}                                                                \
	} while (0)

#define LISTEN_APP_ASSERT(exp, fmt, ...)                                                     \
	while (!(exp)) {                                                                         \
		LISTEN_LOGE("[APP]%s:%d:%s: " fmt, __FILE__, __LINE__, __FUNCTION__, ##__VA_ARGS__); \
		return                                                                           \
              ;                                                                          \
	}
#define LISTEN_ISR_ASSERT(exp, fmt, ...)                                                     \
	while (!(exp)) {                                                                         \
		LISTEN_LOGE("[ISR]%s:%d:%s: " fmt, __FILE__, __LINE__, __FUNCTION__, ##__VA_ARGS__); \
		break;                                                                               \
	}



#define EVTGRP_BIT_TASK_UART1_PROC BIT(0)
#define EVTGRP_BIT_TASK_PROTOCOL_ALGO_PROC BIT(1)
#define EVTGRP_BIT_TASK_ALGO_PROC BIT(2)
#define EVTGRP_BIT_TASK_RECORD_PROC BIT(3)
#define EVTGRP_BIT_TASK_RECORD_CB_PROC BIT(4)
#define EVTGRP_BIT_TASK_UART2_PROC BIT(5)
#define EVTGRP_BIT_TASK_PROTOCOL_BT_PROC BIT(6)

#define EVTGRP_MASK_ALL_TASK BITS(4, 0)

// @描  述: 通用错误码枚举
typedef enum {
	e_listen_error_success = 0,  // 操作成功，或者无错误
	e_listen_error_failed = -1,  // 一般原因导致的失败
	e_listen_error_busy = -2,  // 设备忙导致的失败
	e_listen_error_invalid = -3,  // 无效调度导致的失败
	e_listen_error_unknown = -4,  // 未知语音导致的失败
} listen_error_e;

typedef struct {
	int argc;
	char *argv[6];
} CMD_ARG;

int aiui_get_wakeup(void);
int aiui_all_param_init(void);

#endif /* PROJECT_USER_APP_LISTENAI_SDK_LISTENAI_COMMON_H_ */







