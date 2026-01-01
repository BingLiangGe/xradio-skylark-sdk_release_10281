/*
 * uart_protocol.c
 *
 *  Created on: 2023年2月1日
 *      Author: Administrator
 */

#include "uart_protocol.h"
#include "driver/chip/hal_uart.h"

static frame_desc_u s_send_frame[UART_COM_CNT] __attribute__((aligned(32))) = {{{0}}};


int32_t csk_uart_send(uint8_t uart, void *dat, int len)
{
	int32_t sended = HAL_UART_Transmit_Poll( UART1_ID, (uint8_t *)dat, len);
	uint8_t *pd ;
	pd = (uint8_t *)dat;
	printf("###########csk_tx:");
	for(uint16_t z=0;z<len;z++ )
	{
		printf("%02x ",*(pd+z) );
	}
	printf("\n");

	return sended;
}
uint8_t pack_check(void *dat, uint16_t len)
{
	uint8_t check = 0;
	uint8_t *data = (uint8_t *)dat;
	while (len--)
	{
		check += *data++;
	}
	return check;
}
void pack_send(uint8_t uart, void *dat, int len)
{
	s_send_frame[uart].frame_u.header_t.tag = FRM_HDR_TAG;
	s_send_frame[uart].frame_u.header_t.len = len + 9;  // 9 = FRM_LEN - DAT_LEN

	s_send_frame[uart].frame_u.header_t.frame_id++;
	s_send_frame[uart].frame_u.header_t.head_check = (0 - pack_check(&s_send_frame[uart], 5));  // head check

	s_send_frame[uart].frame_u.data_t.type = 0xF0;
	s_send_frame[uart].frame_u.data_t.address = 0x00;
	memcpy(&s_send_frame[uart].frame_u.data_t.data[0], dat, len);
	s_send_frame[uart].frame_u.data_t.data[len] = (0 - pack_check(&s_send_frame[uart].frame_u.data_t.type, len + 2));

	csk_uart_send(uart, (void *)&s_send_frame[uart], s_send_frame[uart].frame_u.header_t.len);
}


/*#include "uart_proc.h"
#include "sys/sys_heap.h"

#define UART_QUEUE_CNT (5)

struct uart_frame_cmd {
	char *name;
	bool (*exec)(frame_desc_u *head, uint8_t uart);
	frame_desc_u *proto_recv;
};
bool _frame_cmd_send_algo(frame_desc_u *head, uint8_t uart);
bool _frame_cmd_send_bt(frame_desc_u *head, uint8_t uart);

static frame_desc_u s_send_frame[UART_COM_CNT] __attribute__((aligned(32))) = {{{0}}};

// recv frame
static frame_desc_u proto_recv_algo[2] __attribute__((aligned(32))) = {{{0}}};
static frame_desc_u proto_recv_bt[2] __attribute__((aligned(32))) = {{{0}}};

const struct uart_frame_cmd frame_cmd_send[] = {
		{"uart frame algo", _frame_cmd_send_algo, proto_recv_algo},
		{"uart frame bt", _frame_cmd_send_bt, proto_recv_bt}};
const int protocol_task_bit[UART_COM_CNT] = {
		EVTGRP_BIT_TASK_PROTOCOL_ALGO_PROC, EVTGRP_BIT_TASK_PROTOCOL_BT_PROC};

static frame_desc_u *head[UART_COM_CNT] = {NULL};
static up_cmd_u *p_up_cmd[UART_COM_CNT] = {NULL};
uart_fifo_t proto_fifo[UART_COM_CNT] = {
		{.buff = &proto_recv_algo[0],
				.pos = 0,
				.cnt = sizeof(proto_recv_algo) / sizeof(proto_recv_algo[0])},
		{.buff = &proto_recv_bt[0],
				.pos = 0,
				.cnt = sizeof(proto_recv_bt) / sizeof(proto_recv_bt[0])},
};
static int protocol_bufsize = 0;

int
uart_protocol_ram_size(void)
{
	protocol_bufsize = sizeof(s_send_frame) + sizeof(proto_recv_algo) + sizeof(proto_recv_bt) +
					   sizeof(head) + sizeof(p_up_cmd);

	return protocol_bufsize;
}
uint8_t
pack_check(void *dat, uint16_t len)
{
	ALGO_APP_ASSERT(dat != NULL, "[pack_check]dat == NULL");
	uint8_t check = 0;
	uint8_t *data = (uint8_t *)dat;
	while (len--)
		check += *data++;
	return check;
}

void
pack_send(uint8_t uart, void *dat, int len)
{
	ALGO_APP_ASSERT(dat != NULL, "[pack_send]dat == NULL");
	ALGO_APP_ASSERT(uart < UART_COM_CNT, "[pack_send]uart src unknow!");
	s_send_frame[uart].frame_u.header_t.tag = FRM_HDR_TAG;
	s_send_frame[uart].frame_u.header_t.len = len + 9;  // 9 = FRM_LEN - DAT_LEN
	ALGO_LOGV("\n HDR_LEN : %d", s_send_frame[uart].frame_u.header_t.len);
	s_send_frame[uart].frame_u.header_t.frame_id++;
	s_send_frame[uart].frame_u.header_t.head_check =
			(0 - pack_check(&s_send_frame[uart], 5));  // head check
	s_send_frame[uart].frame_u.data_t.type = 0xF0;
	s_send_frame[uart].frame_u.data_t.address = 0x00;
	memcpy(&s_send_frame[uart].frame_u.data_t.data[0], dat, len);
	s_send_frame[uart].frame_u.data_t.data[len] =
			(0 - pack_check(&s_send_frame[uart].frame_u.data_t.type, len + 2));

#if LISTEN_LOG_LEVEL == LISTEN_LOG_LEVEL_VERBOSE
	ALGO_LOG("DATA TO SEND:\n");
	for (int i = 0; i < s_send_frame[uart].frame_u.header_t.len; i++) {
		ALGO_LOG("%02x ", s_send_frame[uart].frame_data[i]);
		if ((i + 1) % 16 == 0) ALGO_LOG("\n");
	}
	ALGO_LOG("\n");
#endif

	uart_send(uart, (void *)&s_send_frame[uart], s_send_frame[uart].frame_u.header_t.len);
}

static bool
_frame_check_head(frame_desc_u *head, uint8_t uart)
{
	ALGO_APP_ASSERT(head != NULL, "[_frame_check_head]head == NULL");
	ALGO_APP_ASSERT(uart < UART_COM_CNT, "[_frame_check_head]uart src unknow!");
	memset(head, 0, sizeof(frame_desc_u));

	if (1 != read_data(uart, (uint8_t *)&(head->frame_data[0]), 1, portMAX_DELAY)) {
		ALGO_LOGE("queue read FRM_HDR_TAG_L error.\n");
		return false;
	} else {
		if (FRM_HDR_TAG_L != head->frame_data[0]) return false;
	}

	if (1 != read_data(uart, (uint8_t *)&(head->frame_data[1]), 1, portMAX_DELAY)) {
		ALGO_LOGE("queue read FRM_HDR_TAG_H error.\n");
		return false;
	} else {
		if (FRM_HDR_TAG_H != head->frame_data[1]) return false;
	}
  size_t rev_len=read_data(uart, (uint8_t *)&(head->frame_data[2]), 4, portMAX_DELAY);
	if (4 != rev_len) {
		ALGO_LOGE("queue read FRM_HDR_LEN -2(4) len=%d error\n.",rev_len);
		{
		   printf("queue read :");
		   for(int i=0;i<rev_len+2;i++)
		   {
		      printf("%02x ",head->frame_data[i]);
		   }
		   printf("\n");
		}
		return false;
	} else {
		if (pack_check((void *)head, FRM_HDR_LEN)) return false;
	}

	return true;
}
static bool
_frame_read_data(frame_desc_u *head, uint8_t uart)
{
	uint16_t to_recv = 0;
	ALGO_APP_ASSERT(head != NULL, "[_frame_read_data]head == NULL");
	ALGO_APP_ASSERT(uart < UART_COM_CNT, "[_frame_read_data]uart src unknow!");
	if (head->frame_u.header_t.len > FRM_MAX_LEN) return false;

	to_recv = head->frame_u.header_t.len - FRM_HDR_LEN;
	uint16_t recv_len = 0;
	uint16_t once_len = 0;
	uint16_t recv_total_len = 0;
	uint8_t *tmp_buf = (uint8_t *)psram_malloc(to_recv);
	if (!tmp_buf) return false;
	while (recv_total_len < to_recv) {
		once_len = to_recv - recv_total_len;
		recv_len = read_data(uart, tmp_buf + recv_total_len, once_len, portMAX_DELAY);
		if (recv_len > 0) recv_total_len += recv_len;
	}
	if (recv_total_len <= to_recv)
		memcpy((uint8_t *)&(head->frame_data[FRM_HDR_LEN]), tmp_buf, recv_total_len);
	if (tmp_buf) {
		psram_free(tmp_buf);
		tmp_buf = NULL;
	}
	if (pack_check((void *)&(head->frame_data[FRM_HDR_LEN]), to_recv)) return false;

#if LISTEN_LOG_LEVEL == LISTEN_LOG_LEVEL_VERBOSE
	ALGO_LOG("DART RECVED :\n");
	for (int i = 0; i < head->frame_u.header_t.len; i++) {
		ALGO_LOG("%02x ", head->frame_data[i]);
		if ((i + 1) % 16 == 0) ALGO_LOG("\n");
	}
	ALGO_LOG("\n");
#endif

	return true;
}

bool
_frame_cmd_send_algo(frame_desc_u *head, uint8_t uart)
{
	ALGO_APP_ASSERT(head != NULL, "[_frame_cmd_send_algo]head == NULL");
	ALGO_APP_ASSERT(uart < UART_COM_CNT, "[_frame_cmd_send_algo]uart src unknow!");
	p_up_cmd[uart] = (up_cmd_u *)&(head->frame_u.data_t.data[0]);
	switch (head->frame_u.data_t.data[0]) {
		case e_up_cmd_software_version:
		case e_up_cmd_esr_angle:
		case e_up_cmd_all_version:
		case e_up_cmd_cst_kw:
		case e_up_cmd_esr_result:

		case e_up_cmd_esr_timeout: {
			uart_send_msg_t msg = {
					.dat = (void *)head,
			};

			BaseType_t ret = xQueueSend(proto_fifo[uart].queue, &msg, 0);
			ALGO_APP_ASSERT(pdPASS == ret, "[UART]xQueueSend");
		} break;
		case e_up_cmd_com_stat: {
			switch (p_up_cmd[uart]->com_stat.status) {
				case e_frame_ready: {
					uart_send_msg_t msg = {
							.dat = (void *)head,
					};

					BaseType_t ret = xQueueSend(proto_fifo[uart].queue, &msg, 0);
					ALGO_APP_ASSERT(pdPASS == ret, "[UART]xQueueSend");
				} break;
				case e_frame_correct: {
					uart_send_msg_t msg = {
							.dat = (void *)head,
					};

					BaseType_t ret = xQueueSend(proto_fifo[uart].queue, &msg, 0);
					ALGO_APP_ASSERT(pdPASS == ret, "[UART]xQueueSend");
					}
					// ALGO_LOGE("correct, never get here");
					//ALGO_LOG("[%s:%d]e_frame_correct\n", __FUNCTION__, __LINE__);
					break;
				case e_frame_error_frame:
				case e_frame_error_argv:
					ALGO_LOGE("[%s:%d] Frame Err\n", __FUNCTION__, __LINE__);
					break;
				default:
					ALGO_LOGE("unknown up cmd");
					break;
			}
		} break;
		default:
			break;
	}
	return true;
}
bool
_frame_cmd_send_bt(frame_desc_u *head, uint8_t uart)
{
	ALGO_APP_ASSERT(head != NULL, "[_frame_cmd_send_bt]head == NULL");
	ALGO_APP_ASSERT(uart < UART_COM_CNT, "[_frame_cmd_send_bt]uart src unknow!");
	switch (head->frame_u.data_t.data[0]) {
		case e_up_cmd_bt_play:
		case e_up_cmd_bt_stop:
		default: {
			uart_send_msg_t msg = {
					.dat = (void *)head,
			};
			BaseType_t ret = xQueueSend(proto_fifo[uart].queue, &msg, 0);
			ALGO_APP_ASSERT(pdPASS == ret, "[UART]xQueueSend");
		} break;
	}
	return true;
}
static bool
_frame_recv(uint8_t uart)
{
	ALGO_APP_ASSERT(uart < UART_COM_CNT, "[_frame_recv]uart src unknow!");
	head[uart] = (frame_desc_u *)&frame_cmd_send[uart]
						 .proto_recv[proto_fifo[uart].pos % proto_fifo[uart].cnt];

	if (_frame_check_head(head[uart], uart) == false) return false;
	if (_frame_read_data(head[uart], uart) == false) return false;
	proto_fifo[uart].pos++;

	return frame_cmd_send[uart].exec(head[uart], uart);
}

void
_task_protocol(void *argv, uint8_t uart)
{
	ALGO_LOGV("task_protocol[in]\n");
	ALGO_APP_ASSERT(uart < UART_COM_CNT, "[_task_protocol]uart src unknow!");
	proto_fifo[uart].queue = xQueueCreate(UART_QUEUE_CNT, sizeof(uart_send_msg_t));
	ALGO_APP_ASSERT(proto_fifo[uart].queue != NULL, "proto mesg[xQueueCreate]");
	xEventGroupSetBits((EventGroupHandle_t)argv, protocol_task_bit[uart]);
	while (1) {
		if (_frame_recv(uart)) {
		} else {
		}
	}
	ALGO_LOGV("[PROTOCOL]Exit...");
	vTaskDelete(NULL);
}

void
task_protocol_algo(void *argv)
{
	_task_protocol(argv, UART_COM_ALGO);
}

void
task_protocol_bt(void *argv)
{
	_task_protocol(argv, UART_COM_BT);
}

*/

