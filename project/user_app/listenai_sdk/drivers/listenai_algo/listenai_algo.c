/*
 * listenai_algo.c
 *
 *  Created on: 2023年3月1日
 *      Author: Administrator
 */
#include "listenai_algo.h"
#include "uart_protocol.h"

static down_cmd_pack_u u_send_cmd_pack __attribute__((aligned(32))) = {{0}};

#define UART_COM_ALGO 0

void send_proc_esr(algo_config_type_e e_algo_config)
{
	switch (e_algo_config) {
		case e_algo_init:
			break;
		case e_algo_start:
			u_send_cmd_pack.cmd_esr.cmd = e_cmd_esr;
#ifdef USE_EVB_CSK4002
			u_send_cmd_pack.cmd_esr.voice_id[0] = 0;
			u_send_cmd_pack.cmd_esr.voice_id[1] = 0;
#else
			u_send_cmd_pack.cmd_esr.voice_id = 0;
#endif
			u_send_cmd_pack.cmd_esr.mode = 3;
			u_send_cmd_pack.cmd_esr.beam = 1;  // if esr then beam always 1
			u_send_cmd_pack.cmd_esr.loop = 1;  // always loop
			u_send_cmd_pack.cmd_esr.timeout = 10;  // always wait	//TODO

#ifdef USE_EVB_CSK4002
			pack_send(UART_COM_ALGO, (void *)&u_send_cmd_pack, 5);
#else
			pack_send(UART_COM_ALGO, (void *)&u_send_cmd_pack, 4);
#endif
			break;
		case e_algo_stop:
			u_send_cmd_pack.cmd_stop.cmd = e_cmd_stop;
			pack_send(UART_COM_ALGO, (void *)&u_send_cmd_pack, 1);
			break;
		case e_algo_deinit:
			break;
		case e_algo_i2s_ch_sel:
			u_send_cmd_pack.cmd_i2s_ch_sel.cmd = e_cmd_i2s_ch_sel;

			uint8_t i2sch[4] = {0};
			uint16_t channel_mask = 0x1283;
			for (uint8_t j = 0; j < 4; j++ )
			{
				i2sch[j] = (uint8_t)(channel_mask >> ((3 - j) * 4) & 0x000f);
				if( i2sch[j] > 8 )
				{
					i2sch[j] = 0;
					printf("<invail %d>\n",j);
				}
			}
			for (uint8_t i = 0; i < 4; i++)
			{
				u_send_cmd_pack.cmd_i2s_ch_sel.data[i] = i2sch[i];
			}
			pack_send(UART_COM_ALGO, (void *)&u_send_cmd_pack, 5);
			break;
		case e_algo_heartbeat:
			//printf("[ALGO:%s:%d] e_algo_heartbeat.\n", __FUNCTION__, __LINE__);
			u_send_cmd_pack.cmd_heartbeat.cmd = e_cmd_heartbeat;
			pack_send(UART_COM_ALGO, (void *)&u_send_cmd_pack, 1);
			break;
//		case e_algo_i2s_test:
//			u_send_cmd_pack.cmd_i2s_test_mode.cmd = e_cmd_i2s_test_mode;
//			u_send_cmd_pack.cmd_i2s_test_mode.opt = 0x01;
//			pack_send(UART_COM_ALGO, (void *)&u_send_cmd_pack, 2);
//			break;
		case e_algo_version_query:
//			u_send_cmd_pack.soft_version.cmd = e_cmd_version_query;
//			pack_send(UART_COM_ALGO, (void *)&u_send_cmd_pack, 1);
			break;
		case e_algo_all_version_query:
//			u_send_cmd_pack.all_version.cmd = e_cmd_all_ver_query;
//			u_send_cmd_pack.all_version.type = version_query_all;
//			pack_send(UART_COM_ALGO, (void *)&u_send_cmd_pack, 2);
			break;
		case e_algo_cst_kw:
//			u_send_cmd_pack.cst_kw.cmd = e_cmd_custom_keyword;
//			u_send_cmd_pack.cst_kw.type = cst_kw_type_wakeup;
//			u_send_cmd_pack.cst_kw.operation = cst_kw_op_replace;
//			memset(u_send_cmd_pack.cst_kw.keys_state, 0, CST_KEYS_STATE_MAX_SIZE);
//			memset(u_send_cmd_pack.cst_kw.keys_txt, 0, CST_KEYS_TXT_MAX_SIZE);
//			strcpy(u_send_cmd_pack.cst_kw.keys_state, _cst_kw.keys_state);
//			strcpy(u_send_cmd_pack.cst_kw.keys_txt, _cst_kw.keys_txt);
//			ALGO_LOGI("keys_txt[%d]=%s", strlen(u_send_cmd_pack.cst_kw.keys_txt), u_send_cmd_pack.cst_kw.keys_txt);
//			ALGO_LOGI("keys_state[%d]=%s", strlen(u_send_cmd_pack.cst_kw.keys_state), u_send_cmd_pack.cst_kw.keys_state);
//			pack_send(UART_COM_ALGO, (void *)&u_send_cmd_pack, sizeof(cmd_cst_kw_t));
			break;
		case e_algo_adc_set:
		{
			  uint8_t adc[4] = {9,9,4,4};
			  u_send_cmd_pack.adc_set.cmd = e_cmd_adc_set;
			  memcpy(u_send_cmd_pack.adc_set.ch,adc,4);
			  pack_send(UART_COM_ALGO, (void *)&u_send_cmd_pack, 5);
			  break;
		}
		default:break;
	}
}

void testcskcmd(void)
{
	send_proc_esr( e_algo_adc_set );
	OS_MSleep(100);
	send_proc_esr( e_algo_i2s_ch_sel );
	OS_MSleep(100);
	send_proc_esr( e_algo_start );
}




