/*
 * mesh_uart.c
 *
 *  Created on: 2022年12月15日
 *      Author: Administrator
 */
#include "user_mesh.h"
#include "driver/chip/hal_uart.h"
#include "driver/chip/hal_gpio.h"

#define UART_DEBUG		1

#define UART_BUFFER_ITEM		3

static UART_T *uartInstance;

//uint8_t UartBuffer[UART_BUFFER_LEN] ={0};

uint8_t UartBuffer[UART_BUFFER_ITEM][64] ={{0}};
uint8_t gucUartItem = 0;
uint8_t gcuUartIdx = 0;
uint8_t gucUartLen	 = 0;
uint8_t gucRdUartItem = 0;


uint8_t gucProvisionOk = 0;
void clear_provision_ok(void)
{
	gucProvisionOk = 0;
}
uint8_t get_provision_ok(void)
{
	return gucProvisionOk;
}
UART_T *uart = NULL;
__nonxip_text void  mesh_uart_rx_callback(void *arg)
{
	 uart=(UART_T *)arg;
	 while(1)
	 {
		if (HAL_UART_IsRxReady(uart) )
		{
			UartBuffer[gucUartItem][gcuUartIdx] = HAL_UART_GetRxData(uart);

			if( (UartBuffer[gucUartItem][gcuUartIdx]==0x8d)&&(UartBuffer[gucUartItem][gcuUartIdx-1]==0x91) )
			{
				gucProvisionOk = 1;
			}
			gcuUartIdx++;
			if( gcuUartIdx==3 )
			{
				if( (UartBuffer[gucUartItem][1]==0)&&(UartBuffer[gucUartItem][2]==0x91) )
				{
					gucUartLen = UartBuffer[gucUartItem][0] ;
				}else
				{
					UartBuffer[gucUartItem][0] = UartBuffer[gucUartItem][1] ;
					UartBuffer[gucUartItem][1] = UartBuffer[gucUartItem][2] ;
					gcuUartIdx--;
				}
			}else if( gcuUartIdx>3 )
			{
				if( (gucUartLen+2)==gcuUartIdx )
				{
					gcuUartIdx = 0;
					if( ++gucUartItem>=UART_BUFFER_ITEM )
					{
						gucUartItem = 0;
					}
				}
			}
		}else
		{
			  break;
		}
	 }
}


void ble_reset(void)
{
  	GPIO_InitParam param;
	param.driving = GPIO_DRIVING_LEVEL_1;
	param.mode = GPIOx_Pn_F1_OUTPUT;
	param.pull = GPIO_PULL_UP;
	HAL_GPIO_Init(GPIO_PORT_A, GPIO_PIN_10, &param);

	HAL_GPIO_WritePin(GPIO_PORT_A, GPIO_PIN_10, GPIO_PIN_LOW);
	OS_MSleep(150);
	HAL_GPIO_WritePin(GPIO_PORT_A, GPIO_PIN_10, GPIO_PIN_HIGH);
	OS_MSleep(100);
}
extern uint8_t get_ir_tx_status(void);
void mesh_uart_send( uint8_t *dat,uint16_t len)
{
	uint8_t dey = 10;
	while( get_ir_tx_status() )
	{
		OS_MSleep(10);
		dey--;
		if(dey==0)break;
	}
	HAL_UART_Transmit_Poll(UART2_ID, (uint8_t *)dat, len);
	#if( DEBUG_ENABLE )
		print_time();printf("uart tx:");
		for( uint8_t i=0;i<len;i++ )
		{
			printf("%02x ",*(dat+i));
		}
		printf("\n");
	#endif
}

void mesh_uart_init(void)
{
	GPIO_InitParam param;
	param.driving = GPIO_DRIVING_LEVEL_1;
	param.mode = GPIOA_P21_F2_UART2_RX;
	param.pull = GPIO_PULL_UP;
	HAL_GPIO_Init(GPIO_PORT_A, GPIO_PIN_21, &param);

	param.driving = GPIO_DRIVING_LEVEL_1;
	param.mode = GPIOA_P22_F2_UART2_TX;
	param.pull = GPIO_PULL_UP;
	HAL_GPIO_Init(GPIO_PORT_A, GPIO_PIN_22, &param);

	UART_InitParam uart_param;
	uart_param.baudRate = 115200;
	uart_param.dataBits = UART_DATA_BITS_8;
	uart_param.stopBits = UART_STOP_BITS_1;
	uart_param.parity = UART_PARITY_NONE;
	uart_param.isAutoHwFlowCtrl = 0;
	HAL_UART_Init(UART2_ID, &uart_param);

	uartInstance = HAL_UART_GetInstance(UART2_ID);
	HAL_UART_EnableRxCallback(UART2_ID,mesh_uart_rx_callback, uartInstance);

	ble_reset();
}

void mesh_uart_process(void)
{
	if( gucRdUartItem!=gucUartItem )
	{
		uint8_t i,packLen = 0;
		packLen =UartBuffer[gucRdUartItem][0] ;
		#if(UART_DEBUG==1)
		if( UartBuffer[gucRdUartItem][3]!=0x88 )
		{
			#if( DEBUG_ENABLE )
			print_time();printf("uart rx:");
			for( i=2;i<(packLen+2);i++ )
			{
				printf("%02x ",UartBuffer[gucRdUartItem][i] );
			}
			printf("\n");
			#endif
		}
		#endif

		if( get_wifi_info( &UartBuffer[gucRdUartItem][2],packLen ) )
		{

		}else if( provision_data_handle( &UartBuffer[gucRdUartItem][2],packLen ) )
		{

		}else if( sigmodel_response_handle( &UartBuffer[gucRdUartItem][2],packLen ) )
		{

		}
		if( ++gucRdUartItem>=UART_BUFFER_ITEM )
		{
			gucRdUartItem = 0;
		}
	}
	provision_process();
}





