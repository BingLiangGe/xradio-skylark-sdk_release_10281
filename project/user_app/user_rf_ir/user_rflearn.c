/*
 * user_rflearn.c
 *
 *  Created on: 2023年2月3日
 *      Author: Administrator
 */

#include "user_rf_ir.h"
#include "driver/chip/hal_timer.h"
#include "kernel/os/os.h"
#include "kernel/os/os_thread.h"

#define RF_LEARN_PIN  GPIO_PIN_9
#define IR_LENRN_PIN  GPIO_PIN_8

#define LEARN_TIMER_PERIOD		 0xFFFF //20ms

uint8_t gucRfLearnEnable = 0;
uint16_t guiRfStartLearnTime = 0;


uint16_t guiBitTime = 0;
uint16_t guiBitHighTime = 0;
uint16_t guiGetPackTime = 0;
uint16_t guiHeadHighTime = 0;
uint16_t guiHeadLowTime = 0;
uint8_t gucBitIdx = 0;
uint8_t packIdx = 0;
rf_data_package_t receivePack[8];
uint32_t bitSym = 0;
uint32_t bitTime = 0;
uint8_t gucGetDataFlag = 0;

uint16_t gulReadTime=0,gulCurTime = 0;

__nonxip_text void gpio_eint_rf_callback(void *arg)
{
	if( HAL_GPIO_ReadPin(GPIO_PORT_A,RF_LEARN_PIN) )
	{
		//printf(".");
		gulReadTime = (uint16_t)HAL_TIMER_GetCurrentValue(TIMER0_ID);
		if( gulReadTime>gulCurTime )
		{
			guiBitTime = ((LEARN_TIMER_PERIOD-gulReadTime)+gulCurTime) ;
		}else
		{
			guiBitTime = (gulCurTime-gulReadTime);
		}
		gulCurTime = gulReadTime;

		if(guiBitTime > 2500)//head or zero
		{
			if( gucBitIdx>22 )
			{
					float ftemp = 0;
					uint16_t zero = 0;
					receivePack[packIdx%8].data_type = 0x73 ; //data type : receive data

					bitSym /= gucBitIdx;
					bitTime /= gucBitIdx ;
					///////// last bit //////////////////////////////////////////////
					ftemp = guiBitHighTime ;
					ftemp /= bitSym ;

					if( ftemp>1.2 )//last bit is '1'
					{
							receivePack[packIdx%8].data[gucBitIdx/8] |= (1<<(7-(gucBitIdx%8)));
					}else // last bit is '0'
					{
							receivePack[packIdx%8].data[gucBitIdx/8] &= (~(1<<(7-(gucBitIdx%8))));
					}
					gucBitIdx++;
					///////// encode type //////////////////////////////////////////////
					ftemp = bitTime;
					ftemp /= bitSym;
					if(ftemp>3.5)
					{
							receivePack[packIdx%8].encode_type = E527;
					}else
					{
							receivePack[packIdx%8].encode_type = E201;
					}
					///////////////////////////////////////////////////////////////////
					guiHeadHighTime -= (guiHeadHighTime/5);
					guiHeadLowTime -= (guiHeadLowTime/5);
					bitSym -= (bitSym/5);
					zero = (guiBitTime-guiBitHighTime);
					zero -= (zero/5);
					receivePack[packIdx%8].retry_cnt = 6;
					receivePack[packIdx%8].head_high_time = guiHeadHighTime ;
					receivePack[packIdx%8].head_low_time = guiHeadLowTime;
					receivePack[packIdx%8].sym = bitSym ;
					receivePack[packIdx%8].zero_time = zero;
					receivePack[packIdx%8].data_len = (gucBitIdx/8);
					gucGetDataFlag = (packIdx%8)+1;
					packIdx++;
					guiGetPackTime = get_user_timetick();
			}
			guiHeadHighTime = guiBitHighTime ;
			guiHeadLowTime = (guiBitTime-guiBitHighTime);

			gucBitIdx = 0;
			bitSym = 0;
			bitTime = 0;
		}else if( guiBitTime>625 )//bit
		{
			if( guiBitHighTime>(guiBitTime-guiBitHighTime) ) //bit 1:bit high time > bit low time
			{
					receivePack[packIdx%8].data[gucBitIdx/8] |= (1<<(7-(gucBitIdx%8)));
					bitSym += (guiBitTime-guiBitHighTime) ;
			}else // bit 0
			{
					receivePack[packIdx%8].data[gucBitIdx/8] &= (~(1<<(7-(gucBitIdx%8))));
					bitSym += guiBitHighTime ;
			}
			bitTime += guiBitTime ;
			if( ++gucBitIdx>120 )
			{
					gucBitIdx = 120 ;
			}
		}else //noise
		{
			gucBitIdx = 0;
		}
	}else
	{
		gulReadTime = (uint16_t)HAL_TIMER_GetCurrentValue(TIMER0_ID);
		if( gulReadTime>gulCurTime )
		{
			guiBitHighTime = ((LEARN_TIMER_PERIOD-gulReadTime)+gulCurTime) ;
		}else
		{
			guiBitHighTime = (gulCurTime-gulReadTime);
		}
	}
}
__nonxip_text void gpio_eint_ir_callback(void *arg)
{

}
void learn_gpio_control(learn_gpio_type_t type)
{
   GPIO_IrqParam irq_param;
   if(type==learn_all_off)
   {
        HAL_GPIO_SetMode(GPIO_PORT_A, IR_LENRN_PIN,GPIOx_Pn_F1_OUTPUT );//
        HAL_GPIO_WritePin(GPIO_PORT_A,IR_LENRN_PIN, GPIO_PIN_HIGH);

        HAL_GPIO_SetMode(GPIO_PORT_A, RF_LEARN_PIN,GPIOx_Pn_F1_OUTPUT );//
        HAL_GPIO_WritePin(GPIO_PORT_A,RF_LEARN_PIN, GPIO_PIN_HIGH );    //GPIO_PIN_LOW

        HAL_GPIO_DisableIRQ(GPIO_PORT_A,RF_LEARN_PIN);
        HAL_GPIO_DisableIRQ(GPIO_PORT_A,RF_LEARN_PIN);
   }else if(type==rf_learn_on)
   {
		printf("rf learn on %d\n",gucRfLearnEnable);

		HAL_GPIO_WritePin(GPIO_PORT_A,IR_LENRN_PIN, GPIO_PIN_LOW);

		HAL_GPIO_SetMode(GPIO_PORT_A, RF_LEARN_PIN,GPIOx_Pn_F6_EINT );//

		irq_param.arg = NULL;
		irq_param.callback = gpio_eint_rf_callback;
		irq_param.event = GPIO_IRQ_EVT_BOTH_EDGE;
		HAL_GPIO_EnableIRQ(GPIO_PORT_A, RF_LEARN_PIN, &irq_param);
   }else if(type==ir_learn_on)
   {
		HAL_GPIO_WritePin(GPIO_PORT_A,RF_LEARN_PIN, GPIO_PIN_LOW);

		HAL_GPIO_SetMode(GPIO_PORT_A, IR_LENRN_PIN,GPIOx_Pn_F6_EINT );//

  		irq_param.arg = NULL;
  		irq_param.callback = gpio_eint_ir_callback;
  		irq_param.event = GPIO_IRQ_EVT_BOTH_EDGE;
  		HAL_GPIO_EnableIRQ(GPIO_PORT_A, IR_LENRN_PIN, &irq_param);
   }
}
uint8_t rx433Data[24]={0};
char rf_receive_data_process(void)
{
		uint8_t i,j,packCnt;
		uint8_t matchCnt = 0,OptIdex=0;
		uint8_t tempCnt;

		if(packIdx>8)
		{
				packCnt = 8;
		}else{
				packCnt = packIdx ;
		}

		for( i=0;i<packCnt;i++ )
		{
				tempCnt = 0;
				for( j=0;j<packCnt;j++ )
				{
						if( (i!=j)&& (receivePack[i].data_len==receivePack[j].data_len) )
						{
								if( SearchSubStr(receivePack[i].data,receivePack[i].data_len,receivePack[j].data,receivePack[j].data_len) )
								{
										uint16_t abs;
										if(receivePack[i].zero_time>receivePack[j].zero_time)
										{
												abs = receivePack[i].zero_time-receivePack[j].zero_time ;
										}else
										{
												abs = receivePack[j].zero_time-receivePack[i].zero_time;
										}
										if( abs<2000)
										{
												tempCnt++;
										}
								}
						}
				}
				if( tempCnt>matchCnt )
				{
						matchCnt = tempCnt ;
						OptIdex = i;
				}
		}
		if( matchCnt>1 )
		{
				printf("learn data->");
				printf("datatype:%d,",receivePack[OptIdex].data_type);
				printf("encodetype:%d,",receivePack[OptIdex].encode_type);
				printf("send cnt:%d,",receivePack[OptIdex].retry_cnt);
				printf("high:%d,",receivePack[OptIdex].head_high_time);
				printf("low:%d,",receivePack[OptIdex].head_low_time);
				printf("sym:%d,",receivePack[OptIdex].sym);
				printf("zero:%d,",receivePack[OptIdex].zero_time);
				printf("len:%d,data:",receivePack[OptIdex].data_len);
				for(i=0;i<receivePack[OptIdex].data_len;i++)
				{
						printf("%02x,",receivePack[OptIdex].data[i]);
				}
				printf("\n");

				rx433Data[0] = receivePack[OptIdex].data_type;
				rx433Data[1] = receivePack[OptIdex].encode_type;
				rx433Data[2] = receivePack[OptIdex].retry_cnt;
				rx433Data[3] = (uint8_t)(receivePack[OptIdex].head_high_time>>8);
				rx433Data[4] = (uint8_t)receivePack[OptIdex].head_high_time;
				rx433Data[5] = (uint8_t)(receivePack[OptIdex].head_low_time>>8);
				rx433Data[6] = (uint8_t)receivePack[OptIdex].head_low_time ;
				rx433Data[7] = (uint8_t)(receivePack[OptIdex].sym>>8);
				rx433Data[8] = (uint8_t)receivePack[OptIdex].sym;
				rx433Data[9] = (uint8_t)(receivePack[OptIdex].zero_time>>8);
				rx433Data[10] = (uint8_t)receivePack[OptIdex].zero_time;
				rx433Data[11] = receivePack[OptIdex].data_len;
				memcpy( (uint8_t*)&rx433Data[12],receivePack[OptIdex].data,10);
				printf("\r\n");
				for(i=0;i<22;i++)
				{
						printf("%2x,",rx433Data[i]);
				}
				printf("\n");
		}

		return 0;
}

uint8_t gucLockProvision = 0;
uint8_t aLockBuf[8] = { 0 };
uint8_t check_lock_package( uint8_t *dat,uint8_t len)
{
	uint8_t i,ck= 0;
	if( *(dat+0)==0xAB )
	{
		for( i=0;i<(len-1);i++ )
		{
			ck += *(dat+i);
		}
		if( *(dat+len-1) == ck )
		{
			return 1;
		}
	}
	return 0;
}
static OS_Thread_t learn_thread_handle;
void rf_learn_task(void *arg)
{
	while(1)
	{
		if(gucGetDataFlag )
		{
				uint8_t i,len;
				len = receivePack[(gucGetDataFlag-1)].data_len ;


				#if 0
				if( gucLockProvision && (len==6))
				{
					if( check_lock_package( receivePack[(gucGetDataFlag-1)].data,6) )
					{
						if( receivePack[(gucGetDataFlag-1)].data[4]==0x20 )
						{
							if( ( aLockBuf[3]!=receivePack[(gucGetDataFlag-1)].data[1] )||\
								( aLockBuf[4]!=receivePack[(gucGetDataFlag-1)].data[2] )||\
								( aLockBuf[5]!=receivePack[(gucGetDataFlag-1)].data[3] ) )
							{
								aLockBuf[0] = 0x13;
								aLockBuf[1] = 0x60;//0x5b;
								aLockBuf[2] = 0xd3;//0xbf;
								aLockBuf[3] = receivePack[(gucGetDataFlag-1)].data[1] ;
								aLockBuf[4] = receivePack[(gucGetDataFlag-1)].data[2] ;
								aLockBuf[5] = receivePack[(gucGetDataFlag-1)].data[3] ;
								request_device_info1((u8)rand(), aLockBuf );
							}
						}
					}
				}
				#endif
				if( (len==8) && check_lock_package(receivePack[(gucGetDataFlag-1)].data,8) )
				{
					if( (aLockBuf[3]!=receivePack[(gucGetDataFlag-1)].data[4])||\
						(aLockBuf[4]!=receivePack[(gucGetDataFlag-1)].data[5])||\
						(aLockBuf[5]!=receivePack[(gucGetDataFlag-1)].data[6]) )
					{
						aLockBuf[0] = receivePack[(gucGetDataFlag-1)].data[1] ;
						aLockBuf[1] = receivePack[(gucGetDataFlag-1)].data[2] ;
						aLockBuf[2] = receivePack[(gucGetDataFlag-1)].data[3] ;
						aLockBuf[3] = receivePack[(gucGetDataFlag-1)].data[4] ;
						aLockBuf[4] = receivePack[(gucGetDataFlag-1)].data[5] ;
						aLockBuf[5] = receivePack[(gucGetDataFlag-1)].data[6] ;
						request_device_info1((u8)rand(), aLockBuf );
					}
				}else if( (len==7)&&(receivePack[(gucGetDataFlag-1)].data[0]==0xAC) )
				{
					if( stop_resend_lock( receivePack[(gucGetDataFlag-1)].data ) )
					{
						printf("get response:");
						for(i=0;i<len;i++)
						{
							printf("%02x,",receivePack[(gucGetDataFlag-1)].data[i]);
						}
						printf("\n");
						gucGetDataFlag = 0;
						break;
					}
				}
				printf("datatype:%d,",receivePack[(gucGetDataFlag-1)].encode_type);
				printf("high:%d,",receivePack[(gucGetDataFlag-1)].head_high_time);
				printf("low:%d,",receivePack[(gucGetDataFlag-1)].head_low_time);
				printf("symc:%d,",receivePack[(gucGetDataFlag-1)].sym);
				printf("zero:%d,",receivePack[(gucGetDataFlag-1)].zero_time);
				printf("len:%d,data:",len);
				for(i=0;i<len;i++)
				{
						printf("%02x,",receivePack[(gucGetDataFlag-1)].data[i]);
				}
				printf("\n");
				gucGetDataFlag = 0;
		}

		if( gucRfLearnEnable )
		{
			if( gucLockProvision )
			{

			}else if( packIdx>15 )
			{
				if( rf_receive_data_process()==0 )
				{
					publish_signalstudy_msg(1,rx433Data,22);
					gucRfLearnEnable = 0;
					packIdx = 0;
					break;
				}else
				{
					packIdx = 0;
				}
			}else if( packIdx && get_timetick_span(guiGetPackTime)>30	)
			{
				packIdx = 0;
				guiGetPackTime = get_user_timetick();
			}
			if( get_timetick_span(guiRfStartLearnTime)>1500 )
			{
				packIdx = 0;
				gucRfLearnEnable = 0;
				gucLockProvision = 0;
			}
		}else
		{
			break;
		}
		OS_MSleep(30);
	}
	gucRfLearnEnable = 0;
	learn_gpio_control(learn_all_off);
	HAL_TIMER_Stop(TIMER0_ID);
	OS_ThreadDelete( &learn_thread_handle );
}

void rf_learn_start(void)
{
	gucLockProvision = 0;
	guiRfStartLearnTime  =get_user_timetick();
	set_timer_period(LEARN_TIMER_PERIOD);
	HAL_TIMER_Start(TIMER0_ID);
	learn_gpio_control(rf_learn_on);
	if( gucRfLearnEnable==0 )
	{
		OS_ThreadCreate( &learn_thread_handle,"rf_learn_task",rf_learn_task,NULL,2,2048 );
	}
	gucRfLearnEnable = 1;
}

void start_provision_rfLock(void)
{
	guiRfStartLearnTime  =get_user_timetick();
	set_timer_period(LEARN_TIMER_PERIOD);
	HAL_TIMER_Start(TIMER0_ID);
	learn_gpio_control(rf_learn_on);
	if( gucRfLearnEnable==0 )
	{
		OS_ThreadCreate( &learn_thread_handle,"rf_learn_task",rf_learn_task,NULL,2,2048 );
	}
	memset(aLockBuf,0,8);
	gucRfLearnEnable = 1;
	gucLockProvision = 1;
	printf("start bind lock...\n");
}






