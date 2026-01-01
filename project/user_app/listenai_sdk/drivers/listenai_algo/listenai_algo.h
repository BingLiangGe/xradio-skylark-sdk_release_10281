/*
 * listenai_algo.h
 *
 *  Created on: 2023年3月1日
 *      Author: Administrator
 */

#ifndef PROJECT_USER_APP_LISTENAI_SDK_DRIVERS_LISTENAI_ALGO_LISTENAI_ALGO_H_
#define PROJECT_USER_APP_LISTENAI_SDK_DRIVERS_LISTENAI_ALGO_LISTENAI_ALGO_H_

#include "includes.h"

typedef enum {
	e_algo_none = 0,
	e_algo_init = 1,
	e_algo_start = 2,
	e_algo_stop = 3,
	e_algo_deinit = 4,
	e_algo_i2s_ch_sel = 5,
	e_algo_i2s_test = 6,
	e_algo_heartbeat = 7,
	e_algo_version_query = 8,
	e_algo_all_version_query = 9,
	e_algo_cst_kw = 10,
	e_algo_adc_set =11,
} algo_config_type_e;


#endif /* PROJECT_USER_APP_LISTENAI_SDK_DRIVERS_LISTENAI_ALGO_LISTENAI_ALGO_H_ */
