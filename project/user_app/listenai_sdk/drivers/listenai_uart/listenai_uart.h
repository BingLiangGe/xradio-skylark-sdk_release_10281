/*
 * listenai_uart.h
 *
 *  Created on: 2023年2月1日
 *      Author: Administrator
 */

#ifndef PROJECT_USER_APP_LISTENAI_SDK_DRIVERS_LISTENAI_UART_LISTENAI_UART_H_
#define PROJECT_USER_APP_LISTENAI_SDK_DRIVERS_LISTENAI_UART_LISTENAI_UART_H_

#include "includes.h"
#include "driver/chip/hal_uart.h"

extern uint8_t gucGetOutlineCmd ;

#define BAUDRATE_115200 (115200)
#define BAUDRATE_1500000 (1500000)
#define BAUDRATE_3000000 (3000000)

#define UARTID_ALGO UART1_ID

// UART DMA Init
void uart_dma_init(UART_ID uart_id, uint32_t baud_rate);
// UART DMA Deinit
void uart_dma_deinit(UART_ID uart_id);

int32_t uart_receive_dma(UART_ID uart_id, uint8_t *buf, int32_t size, uint32_t msec);
int32_t uart_transmit_dma(UART_ID uart_id, const uint8_t *buf, int32_t size);

void csk_uart_recv_init(void);
#endif /* PROJECT_USER_APP_LISTENAI_SDK_DRIVERS_LISTENAI_UART_LISTENAI_UART_H_ */
