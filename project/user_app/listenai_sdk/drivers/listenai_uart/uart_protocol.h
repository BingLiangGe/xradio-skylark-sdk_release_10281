/*
 * uart_protocol.h
 *
 *  Created on: 2023年2月1日
 *      Author: Administrator
 */

#ifndef PROJECT_USER_APP_LISTENAI_SDK_DRIVERS_LISTENAI_UART_UART_PROTOCOL_H_
#define PROJECT_USER_APP_LISTENAI_SDK_DRIVERS_LISTENAI_UART_UART_PROTOCOL_H_

#include "includes.h"

#define USE_EVB_CSK4002

#define UART_COM_CNT 2
#define FRM_HDR_TAG (0x4658)  // XF
#define FRM_MAX_LEN 512

#define CST_KEYS_STATE_MAX_SIZE 256
#define CST_KEYS_TXT_MAX_SIZE 36

typedef struct {
	uint8_t cmd;
} cmd_stop_t;

typedef struct {
	uint8_t cmd;
#ifdef USE_EVB_CSK4002
	uint8_t	voice_id[2];		// voice id
#else
	uint8_t voice_id;  // voice id
#endif
	struct {
		uint8_t mode : 4;  // 3:0 esr_mode
		uint8_t beam : 3;  // 6:4 asr_beam
		uint8_t loop : 1;  // 7 loop
	};
	uint8_t timeout;  // recognize timeout
} cmd_esr_t;

typedef struct {
	uint8_t cmd;
	uint8_t data[4];
} cmd_i2s_ch_sel_t;

typedef struct {
	uint8_t cmd;
} cmd_heartbeat_t;

typedef struct {
	uint8_t cmd;
	uint8_t opt;
} cmd_i2s_test_mode_t;

typedef struct {
	uint8_t cmd;
	uint8_t version[4];
} cmd_pack_soft_version_t;

typedef struct {
	uint8_t cmd;
	uint8_t type;  //       master  |  cae	| ear 	| ...
	uint8_t ver_1[32];  //   base	|  .a	| .a 	| ...
	uint8_t ver_2[32];  //  build   |  mlp 	| mlp	| ...
} cmd_pack_all_version_t;

typedef struct {
	uint8_t cmd;
	uint8_t type;
	uint8_t operation;
	uint8_t keys_txt[CST_KEYS_TXT_MAX_SIZE];
	uint8_t keys_state[CST_KEYS_STATE_MAX_SIZE];
	uint8_t delete_keys[128];
} cmd_cst_kw_t;

typedef struct {
  uint8_t cmd;
  uint8_t ch[4];
}cmd_adc_set_t;

typedef union {
	cmd_stop_t cmd_stop;
	cmd_esr_t cmd_esr;
	cmd_i2s_ch_sel_t cmd_i2s_ch_sel;
	cmd_heartbeat_t cmd_heartbeat;
	cmd_i2s_test_mode_t cmd_i2s_test_mode;
	cmd_pack_soft_version_t soft_version;
	cmd_pack_all_version_t all_version;
	cmd_cst_kw_t cst_kw;
	cmd_adc_set_t  adc_set;
} down_cmd_pack_u;

typedef enum {
	e_cmd_version_query = 0x03,
	e_cmd_stop = 0x10,
	e_cmd_esr = 0x11,
	e_cmd_i2s_ch_sel = 0x15,
	e_cmd_adc_set    = 0x16,
	e_cmd_all_ver_query = 0x19,
	e_cmd_custom_keyword = 0x20,
	e_cmd_heartbeat = 0xff
} down_cmd_e;

typedef union {
	uint8_t frame_data[FRM_MAX_LEN];
	struct {
		struct {
			uint16_t tag;
			uint16_t len;
			uint8_t frame_id;
			uint8_t head_check;
		} header_t;
		struct {
			uint8_t type;
			uint8_t address;
			uint8_t data[1];  // last byte for checksum
		} data_t;
	} frame_u;
} frame_desc_u;


void pack_send(uint8_t uart, void *dat, int len);

/*
#define FRM_HDR_TAG (0x4658)  // XF
#define FRM_HDR_TAG_L (0x58)  // X
#define FRM_HDR_TAG_H (0x46)  // F
#define FRM_MAX_LEN 512
#define FRM_HDR_LEN (6)

#define FRM_DAT_LEN        (3)
#define TEXT_INFO          (4)
#define TEXT_HDR           (FRM_HDR_LEN + FRM_DAT_LEN + TEXT_INFO)
#define TEXT_MAX_LEN       (FRM_MAX_LEN - TEXT_HDR)
#define ANGLE_INFO         (2)
#define ANGLE_HDR          (FRM_HDR_LEN + FRM_DAT_LEN + ANGLE_INFO)
#define ANGLE_MAX_LEN      (FRM_MAX_LEN - ANGLE_HDR)

#define CST_KEYS_STATE_MAX_SIZE 256
#define CST_KEYS_TXT_MAX_SIZE 36

#define USE_EVB_CSK4002

typedef union {
	uint8_t frame_data[FRM_MAX_LEN];
	struct {
		struct {
			uint16_t tag;
			uint16_t len;
			uint8_t frame_id;
			uint8_t head_check;
		} header_t;
		struct {
			uint8_t type;
			uint8_t address;
			uint8_t data[1];  // last byte for checksum
		} data_t;
	} frame_u;
} frame_desc_u;

typedef struct {
	void *dat;
} uart_send_msg_t;

typedef struct {
	QueueHandle_t queue;
	frame_desc_u *buff;
	uint32_t pos;
	uint32_t cnt;
} uart_fifo_t;

extern uart_fifo_t proto_fifo[UART_COM_CNT];

typedef enum {
	e_cmd_version_query = 0x03,
	e_cmd_stop = 0x10,
	e_cmd_esr = 0x11,
	e_cmd_i2s_ch_sel = 0x15,
//	e_cmd_i2s_test_mode = 0x16,
  e_cmd_adc_set    = 0x16,
	e_cmd_all_ver_query = 0x19,
	e_cmd_custom_keyword = 0x20,
	e_cmd_heartbeat = 0xff
} down_cmd_e;

typedef enum {
	version_query_all = 0x00,
	version_query_master = 0x01,
	version_query_cae = 0x02,
	version_query_esr = 0x03,
} all_version_query_e;

typedef enum {
	cst_kw_type_wakeup = 0x00,
	cst_kw_type_cmd = 0x01,
} cmd_cst_kw_type_e;

typedef enum {
	cst_kw_op_add = 0x00,
	cst_kw_op_replace = 0x01,
	cst_kw_op_delete = 0x02,
} cmd_cst_kw_operation_e;

typedef enum {
	cst_kw_result_success = 0x01,
	cst_kw_result_failed_400 = 0x02,
	cst_kw_result_failed_500 = 0x03,
} cmd_cst_kw_result_e;

typedef struct {
	uint8_t cmd;
} cmd_stop_t;

typedef struct {
	uint8_t cmd;
#ifdef USE_EVB_CSK4002
	uint8_t	voice_id[2];		// voice id
#else
	uint8_t voice_id;  // voice id
#endif
	struct {
		uint8_t mode : 4;  // 3:0 esr_mode
		uint8_t beam : 3;  // 6:4 asr_beam
		uint8_t loop : 1;  // 7 loop
	};
	uint8_t timeout;  // recognize timeout
} cmd_esr_t;

typedef struct {
	uint8_t cmd;
	uint8_t data[4];
} cmd_i2s_ch_sel_t;

typedef struct {
	uint8_t cmd;
} cmd_heartbeat_t;

typedef struct {
	uint8_t cmd;
	uint8_t opt;
} cmd_i2s_test_mode_t;

typedef struct {
	uint8_t cmd;
	uint8_t version[4];
} cmd_pack_soft_version_t;

typedef struct {
	uint8_t cmd;
	uint8_t type;  //       master  |  cae	| ear 	| ...
	uint8_t ver_1[32];  //   base	|  .a	| .a 	| ...
	uint8_t ver_2[32];  //  build   |  mlp 	| mlp	| ...
} cmd_pack_all_version_t;

typedef struct {
	uint8_t cmd;
	uint8_t type;
	uint8_t operation;
	uint8_t keys_txt[CST_KEYS_TXT_MAX_SIZE];
	uint8_t keys_state[CST_KEYS_STATE_MAX_SIZE];
	uint8_t delete_keys[128];
} cmd_cst_kw_t;

typedef struct {
  uint8_t cmd;
  uint8_t ch[4];
}cmd_adc_set_t;

typedef union {
	cmd_stop_t cmd_stop;
	cmd_esr_t cmd_esr;
	cmd_i2s_ch_sel_t cmd_i2s_ch_sel;
	cmd_heartbeat_t cmd_heartbeat;
	cmd_i2s_test_mode_t cmd_i2s_test_mode;
	cmd_pack_soft_version_t soft_version;
	cmd_pack_all_version_t all_version;
	cmd_cst_kw_t cst_kw;
	cmd_adc_set_t  adc_set;
} down_cmd_pack_u;

/////// UP CMD  //////////////////////////////
typedef enum {
	e_up_cmd_com_stat = 0x01,
	e_up_cmd_software_version = 0x02,
	e_up_cmd_all_version = 0x04,
	e_up_cmd_esr_result = 0x10,
	e_up_cmd_esr_timeout = 0x11,
	e_up_cmd_esr_angle = 0x12,
	e_up_cmd_bt_play = 0x21,
	e_up_cmd_bt_stop = 0x22,
#ifdef __CONFIG_FACTORY_TEST
	e_up_cmd_bt_record = 0x23,
#endif
	e_up_cmd_cst_kw = 0x30,
} up_cmd_e;

typedef enum {
	e_frame_ready = 0x00,
	e_frame_correct = 0x10,
	e_frame_error_frame = 0x11,
	e_frame_error_argv = 0x12,
	e_frame_tts_unsupport = 0x13,
	e_frame_cnt = 0x14
} frame_info_e;

typedef struct {
	uint8_t cmd;
	uint8_t status;
} up_cmd_com_stat_t;

typedef union {
#ifdef USE_EVB_CSK4002
	uint8_t		data[200 + 4];
#else
	uint8_t data[300];
#endif
	struct {
		uint8_t cmd;
#ifdef USE_EVB_CSK4002
		uint8_t		key_id[2];
		uint8_t		id_score[2];
#else
		uint8_t key_id;
		uint16_t id_score;
#endif
		uint8_t id_text[1];
	} esr_result_t;  // size = 6byte, not 5 byte
} up_cmd_esr_result_t;

typedef struct {
	uint8_t cmd;
	uint8_t type;
} up_cmd_esr_err_result_t;

typedef union {
       uint8_t data[300];
       struct {
			uint8_t cmd;
			uint8_t key_id;
			uint8_t angle[1];
       } esr_angle_t;
}up_cmd_esr_angle_u;

typedef struct {
	uint8_t cmd;
	uint8_t status;
} up_cmd_cst_kw_t;



typedef union {
	up_cmd_com_stat_t com_stat;
	up_cmd_esr_angle_u esr_angle;
	up_cmd_esr_result_t esr_result;
	up_cmd_esr_err_result_t esr_err_result;
	cmd_pack_soft_version_t soft_version;
	cmd_pack_all_version_t all_version;
	up_cmd_cst_kw_t cst_kw;
} up_cmd_u;

uint8_t pack_check(void *dat, uint16_t len);
void pack_send(uint8_t uart, void *dat, int len);
void task_protocol(void *argv);
int uart_protocol_ram_size(void);
void task_protocol_bt(void *argv);
void task_protocol_algo(void *argv);
*/



#endif /* PROJECT_USER_APP_LISTENAI_SDK_DRIVERS_LISTENAI_UART_UART_PROTOCOL_H_ */
