/*
 * user_timer.c
 *
 *  Created on: 2023年1月4日
 *      Author: Administrator
 */

#include "user_rf_ir.h"
#include "driver/chip/hal_timer.h"
#include "driver/chip/hal_pwm.h"

#define TIMERID				TIMER0_ID
#define HFCLOCK				40000000		/*External clock frequency (Hz)*/
#define CLK_PRESCALER		32			/*clock prescale*/
#define PWM_OUTPUT_CHL    	PWM_GROUP1_CH3
#define PWM_OUTPUT_MODE		PWM_CYCLE_MODE
void pwm_init(void)
{
/*
	GPIO_InitParam param;
	param.driving = GPIO_DRIVING_LEVEL_0;
	param.mode = GPIOx_Pn_F1_OUTPUT;
	param.pull = GPIO_PULL_DOWN;
	HAL_GPIO_Init(GPIO_PORT_A,GPIO_PIN_11, &param);
	HAL_GPIO_WritePin( GPIO_PORT_A,GPIO_PIN_11, GPIO_PIN_LOW);
*/
	PWM_ClkParam clk_param;
	clk_param.clk = PWM_CLK_HOSC;
	clk_param.div = PWM_SRC_CLK_DIV_1;
	if ( HAL_PWM_GroupClkCfg(PWM_OUTPUT_CHL / 2, &clk_param)!=HAL_OK )
	{
		printf("%s(): %d, PWM group clk config error\n", __func__, __LINE__);
	}
}
void SetPwmFreq(int freqVaule)
{
	PWM_ChInitParam ch_param;
	int max_duty_ratio = 0;

	ch_param.hz = freqVaule;
	ch_param.mode = PWM_OUTPUT_MODE;
	ch_param.polarity = PWM_HIGHLEVE;
	max_duty_ratio = HAL_PWM_ChInit(PWM_OUTPUT_CHL, &ch_param) ;
	if( max_duty_ratio==-1 )
	{
		printf("%s(): %d, PWM ch init error\n", __func__, __LINE__);
		return ;
	}
	if ( HAL_PWM_ChSetDutyRatio(PWM_OUTPUT_CHL, max_duty_ratio / 2)!= HAL_OK)
	{
		printf("%s(): %d, PWM set duty ratio error\n", __func__, __LINE__);
	}
}

void StopPwm(void)
{
    HAL_PWM_EnableCh(PWM_OUTPUT_CHL, PWM_OUTPUT_MODE, 0);
}
void StartPwm(void)
{
    HAL_PWM_EnableCh(PWM_OUTPUT_CHL, PWM_OUTPUT_MODE, 1);
}

void testpwm(void)
{
	StartPwm();
	printf("start pwm\n");
	OS_MSleep(3000);
	StopPwm();
	printf("stop pwm\n");
}

void set_timer_period(uint32_t period)
{
	TIMER->TIMERx[TIMERID].LOAD_VAL = period;
}


//byte 0: data type
//byte 1: data len
//byte 2-x:data
uint8_t *pRfIrData[16] = {0};
uint8_t gucSigSdx = 0;
uint8_t gucSigRdx = 0;
void save_signal_data(u8 signalType,u8 *dat, u8 len )
{
	if( pRfIrData[gucSigSdx]!=NULL )
	{
		psram_free( pRfIrData[gucSigSdx] );
	}
	pRfIrData[gucSigSdx] = (u8*)psram_malloc( (len+6) );
	*(pRfIrData[gucSigSdx]+0) = signalType ;
	memcpy( (pRfIrData[gucSigSdx]+1),dat,len );

	if( ++gucSigSdx>=16 )
	{
		gucSigSdx = 0;
	}
}

uint8_t lockData[24] = {0};
uint8_t gucLockTxCnt = 0;
uint16_t guiLockCtrlTime = 0;
void save_lock_data(u8 signalType,u8 *dat, u8 len )
{
	lockData[0] = signalType ;
	memcpy( &lockData[1],dat,len);
	gucLockTxCnt = 3;//5;
	start_provision_rfLock();
}

uint8_t shadingData[24] = {0};
uint8_t gucShadingTxCnt = 0;
uint16_t guiShadingCtrlTime = 0;
void save_shading_data(u8 *dat, u8 len )
{
	shadingData[0] = len ;
	memcpy( &shadingData[1],dat,len);
	gucShadingTxCnt = 8;
}


uint8_t stop_resend_lock(uint8_t *dat)
{
	if( gucLockTxCnt )
	{
		if( (lockData[14]==*(dat+1))&&(lockData[15]==*(dat+2))&&(lockData[16]==*(dat+3)) )
		{
			uint8_t save[16] = {0};
			uint16_t addr = 0;
			save[0] = 2;
			SetPackTime(save);
			save[3] = PUB_POST_MSG;
			save[4] = *(dat+2);
			save[5] = *(dat+3);
			save[6] = POWERSTATE ;
			addr = *(dat+2);
			addr <<= 8;
			addr |= *(dat+3);
			save[7] = get_pId_byAddr( addr );
			save[8] = 0;
			save[9] = *(dat+5);
			InsertData(SendToServerDatas,save);
		}

		gucLockTxCnt = 0;
		return 1;
	}
	return 0;
}

uint16_t *pTimeData = NULL;
uint8_t gucTxStatus = 0;
uint8_t gucTxCnt = 0;
uint16_t guiTxBitIdx = 0;
uint16_t guiBitLen = 0;
uint16_t gucTxTime = 0;
uint8_t signal_finish_flag = 0;//jeff add

uint8_t get_ir_tx_status(void)
{
	return gucTxStatus ;
}
void signal_data_process(void)
{
	if( gucTxStatus || get_timetick_span(gucTxTime)<5 )
	{
		if(gucTxStatus&&get_timetick_span(gucTxTime)>250)
		{
			gucTxStatus = 0;
			StopPwm();
			RF_SEND_LOW();
		}
		return;
	}
	if( (gucTxStatus==0)&&(gucSigRdx!=gucSigSdx)&&(gucRfLearnEnable==0) )
	{
		if( pRfIrData[gucSigRdx]!=NULL )
		{
			if( pTimeData!=NULL )
			{
				psram_free( pTimeData );
				pTimeData = NULL;
			}
			uint16_t mlen=0, dlen=0, i=0,b=0;
			uint8_t temp;

			//printf("proces data %d\n",gucSigRdx);
			if( (*(pRfIrData[gucSigRdx]+0)==0x77)||(*(pRfIrData[gucSigRdx]+0)==0x73) )//rf data
			{
				//0x77,0x16,0x77,0x01,0x05,0x12,0xf7,0x02,0x5d,0x00,0xc8,0x23,0x28,0x08,0x5c,0xe8,0x10,0xf8,0xfe,0xff,0xdc,0xce,0x00,0x00
				//0,type 0x77
				//1,package tyep 0x77
				//2,encode type,1 e201, 2 e547
				//3,send cnt
				//4-5,hight time
				//6-7,low time
				//8-9,sym
				//10-11,zero
				//12,data len
				//13-x,data
				uint16_t sym,zero;
				dlen = *(pRfIrData[gucSigRdx]+12);
				mlen = dlen*8*2*2+8 ;
				pTimeData = (uint16_t*)psram_malloc(mlen);
				memset(pTimeData,0,mlen);

				*(pTimeData+0) = (*(pRfIrData[gucSigRdx]+4)<<8) | *(pRfIrData[gucSigRdx]+5);//head high time
				*(pTimeData+1) = (*(pRfIrData[gucSigRdx]+6)<<8) | *(pRfIrData[gucSigRdx]+7);//head low time
				sym = (*(pRfIrData[gucSigRdx]+8)<<8)|*(pRfIrData[gucSigRdx]+9);//sym
				zero = (*(pRfIrData[gucSigRdx]+10)<<8)|*(pRfIrData[gucSigRdx]+11);//zero
				guiBitLen = 2;
				for( i=0;i<dlen;i++ )
				{
					temp = *(pRfIrData[gucSigRdx]+13+i);
					for( b=0; b<8; b++ )
					{
						if( temp&0x80 )
						{
							if( *(pRfIrData[gucSigRdx]+2)==1 )//E201
							{
								*(pTimeData+guiBitLen) = (sym*2); guiBitLen++; // bit 1 high time
								*(pTimeData+guiBitLen) = sym; guiBitLen++;     // bit 1 low time
							}else if( *(pRfIrData[gucSigRdx]+2)==2 )//E207
							{
								*(pTimeData+guiBitLen) = (sym*3); guiBitLen++; // bit 1 high time
								*(pTimeData+guiBitLen) = sym; guiBitLen++;     // bit 1 low time
							}
						}else
						{
							if( *(pRfIrData[gucSigRdx]+2)==1 )//E201
							{
								*(pTimeData+guiBitLen) = sym; guiBitLen++;     // bit 0 high time
								*(pTimeData+guiBitLen) = (sym*2); guiBitLen++; // bit 0 low time
							}else if( *(pRfIrData[gucSigRdx]+2)==2 )//E207
							{
								*(pTimeData+guiBitLen) = sym; guiBitLen++;     // bit 0 high time
								*(pTimeData+guiBitLen) = (sym*3); guiBitLen++; // bit 0 low time
							}
						}
						temp <<= 1;
					}
				}
				*(pTimeData+guiBitLen-1) += zero;
				gucTxCnt = *(pRfIrData[gucSigRdx]+3);
				gucTxTime = get_user_timetick() ;
				gucTxStatus = 1;
				//printf("mlen %d,%d\n",mlen,guiBitLen);
			}else if( *(pRfIrData[gucSigRdx]+0)==1 ) //ir data
			{
				// ir: 1d,00,00,00,00,00,38,82,55,02,4c,82,55,06,99,cl,23,32,c2 00,11,8d,g3,00,20,c0,01 14,2a,00
				//0,type
				//1d, //1, len
				//00,00,00,00, //2-5, reserve
				//00, //6, 00低位先发，0f高位先发
				//38, //7, 发射频率
				//82,55,//8-9, bit 0载波时间（(0x82&0x7f)<<8+0x55)
				//02,4c,//10-11, bit 0空闲时间（(0x02&0x7f)<<8+0x4c)
				//82,55,//12-13, bit 1载波时间（(0x82&0x7f)<<8+0x55)
				//06,99,//14-15, bit 1空闲时间（(0x06&0x7f)<<8+0x99)
				//cl,  //16, 头部载波标志
				//23,32,//17-18,头部载波时间（0x23<<8+0x32）
				//c2，//19,头部空闲标志
				//00, //20, 0xfff0us时间数量
				//11,8d, //21-22,头部空闲时间 (0x11<<8+0x8d)
				//c3, //23, 数据标志
				//00,20, //24-25,数据bit个数 (0x00<<8+0x20)
				//c0,01 14,2a,00,//27-x 数据
				u16 idx=0,packLen=0;
				uint8_t firstBit = 0,bitFlag = 0;
				uint16_t bit0High,bit0Low,bit1High,bit1Low;

				packLen = *(pRfIrData[gucSigRdx]+1) ;
				for( idx=16;idx<packLen;idx++ )
				{
					if( *(pRfIrData[gucSigRdx]+idx)==0xC1 )
					{
						mlen += 2;
						idx += 2;
					}else if( *(pRfIrData[gucSigRdx]+idx)==0xC2 )
					{
						mlen += 2;
						idx += 3;
					}else if( *(pRfIrData[gucSigRdx]+idx)==0xC3 )
					{
						u16 bitlen;
						bitlen =  (*(pRfIrData[gucSigRdx]+idx+1)<<8) | *(pRfIrData[gucSigRdx]+idx+2);
						mlen += (bitlen*2*2);
						idx += 2;
						idx += (bitlen/8);
						if( bitlen%8 )
						{
							idx += 1;
						}
					}else
					{
						break;
					}
				}
				mlen += 8;

				if( purifier_move_code( (pRfIrData[gucSigRdx]+1) ) )
				{
					mlen += 360*2;
				}

				pTimeData = (uint16_t*)psram_malloc(mlen);
				memset(pTimeData,0,mlen);
				if( *(pRfIrData[gucSigRdx]+6)&0x0F )//高位先发
				{
					firstBit = 7;
				}else//低位先发
				{
					firstBit = 0;
				}
				bit0High = ((*(pRfIrData[gucSigRdx]+8)&0x7f)<<8) | *(pRfIrData[gucSigRdx]+9);
				bit0Low = ((*(pRfIrData[gucSigRdx]+10)&0x7f)<<8) | *(pRfIrData[gucSigRdx]+11);
				bit1High = ((*(pRfIrData[gucSigRdx]+12)&0x7f)<<8) | *(pRfIrData[gucSigRdx]+13);
				bit1Low = ((*(pRfIrData[gucSigRdx]+14)&0x7f)<<8) | *(pRfIrData[gucSigRdx]+15);
				//printf("->%d,%d,%d,%d\n",bit0High,bit0Low,bit1High,bit1Low);
				guiBitLen = 0;
				for( idx=16;idx<packLen;idx++ )
				{
					if( *(pRfIrData[gucSigRdx]+idx)==0xC1 )
					{
						if( bitFlag )
						{
							if(guiBitLen)guiBitLen--;
							*( pTimeData+guiBitLen ) += ( (*(pRfIrData[gucSigRdx]+idx+1)<<8) | *(pRfIrData[gucSigRdx]+idx+2) );
						}else
						{
							*( pTimeData+guiBitLen ) =  (*(pRfIrData[gucSigRdx]+idx+1)<<8) | *(pRfIrData[gucSigRdx]+idx+2) ;
						}
						guiBitLen++;
						idx += 2;
						bitFlag = 1;
					}else if( *(pRfIrData[gucSigRdx]+idx)==0xC2 )
					{
						if( bitFlag==0 )
						{
							if(guiBitLen)guiBitLen--;
							*( pTimeData+guiBitLen ) += ( (*(pRfIrData[gucSigRdx]+idx+2)<<8) | *(pRfIrData[gucSigRdx]+idx+3) );
						}else
						{
							*( pTimeData+guiBitLen ) =  (*(pRfIrData[gucSigRdx]+idx+2)<<8) | *(pRfIrData[gucSigRdx]+idx+3);
						}
						guiBitLen++;
						idx += 3;
						bitFlag = 0;
					}else if( *(pRfIrData[gucSigRdx]+idx)==0xC3 )
					{
						u8 temp;
						u16 bitlen;
						bitlen =  (*(pRfIrData[gucSigRdx]+idx+1)<<8) | *(pRfIrData[gucSigRdx]+idx+2);
						i = 0;
						while( i<bitlen )
						{
							temp = *( pRfIrData[gucSigRdx]+idx+3+(i/8) ) ;
							for( b=0; b<8; b++ )
							{
								if( firstBit )
								{
									if( temp&0x80 )//bit 1
									{
										*(pTimeData+guiBitLen) = bit1High; guiBitLen++;
										*(pTimeData+guiBitLen) = bit1Low; guiBitLen++;
									}else //bit 0
									{
										*(pTimeData+guiBitLen) = bit0High; guiBitLen++;
										*(pTimeData+guiBitLen) = bit0Low; guiBitLen++;
									}
									temp <<= 1;
								}else
								{
									if( temp&0x01 )//bit 1
									{
										*(pTimeData+guiBitLen) = bit1High; guiBitLen++;
										*(pTimeData+guiBitLen) = bit1Low; guiBitLen++;
									}else //bit 0
									{
										*(pTimeData+guiBitLen) = bit0High; guiBitLen++;
										*(pTimeData+guiBitLen) = bit0Low; guiBitLen++;
									}
									temp >>= 1;
								}
								i++;
								if( i>=bitlen )
								{
									break;
								}
							}
						}
						if( (*(pRfIrData[gucSigRdx]+6)&0xF0)==0 )
						{
						   *(pTimeData+guiBitLen) = bit0High; guiBitLen++;
						   bitFlag = 1;
						}else
						{
							bitFlag = 0;
						}
						idx += 2;
						idx += (bitlen/8);
						if( bitlen%8 )
						{
							idx += 1;
						}
					}else
					{
						break;
					}
				}
				if( guiBitLen%2 )
				{
					*(pTimeData+guiBitLen) = 38000; guiBitLen++;
				}
//				for( i=0;i<guiBitLen;i++ )
//				{
//					printf("%d,",*(pTimeData+i));
//				}
				if( purifier_move_code( (pRfIrData[gucSigRdx]+1) ) )
				{
					uint8_t m ;
					for( m=0;m<90;m++ )
					{
						*(pTimeData+guiBitLen) = 9000; guiBitLen++;
						*(pTimeData+guiBitLen) = 2300; guiBitLen++;
						*(pTimeData+guiBitLen) = 566; guiBitLen++;
						*(pTimeData+guiBitLen) = 39500; guiBitLen++;
					}
				}else
				{
					gucTxCnt = 1;
				}
				gucTxTime = get_user_timetick() ;
				gucTxStatus = 2;

				pwm_init();
				SetPwmFreq(38000);
				StopPwm();
				//printf("\ntxLen %d,%d\n",mlen,guiBitLen);
			}
			for( i=0;i<guiBitLen;i++ )
			{
				*(pTimeData+i) += (*(pTimeData+i)>>3);
			}
			set_timer_period( *(pTimeData+0) );
			guiTxBitIdx = 1;
			HAL_TIMER_Start(TIMERID);
			psram_free( pRfIrData[gucSigRdx] );
			pRfIrData[gucSigRdx] = NULL;
			print_time();printf("\nsignal start.%d..len->%d..\n",gucTxStatus,guiBitLen);
		}
		if( ++gucSigRdx>=16 )
		{
			gucSigRdx = 0;
		}
	}else if((gucTxStatus==0)&&gucLockTxCnt&&get_timetick_span(guiLockCtrlTime)>100 )
	{
		learn_gpio_control(learn_all_off);
		if( gucLockTxCnt<2 )
		{
			gucLockTxCnt = 0;
			return;
		}
		//printf("--------------------------%d\n",gucLockTxCnt);
		guiLockCtrlTime = get_user_timetick();
		gucLockTxCnt--;


		uint16_t mlen=0, dlen=0, i=0,b=0;
		uint8_t temp;
		uint16_t sym,zero;

		dlen = lockData[12];
		mlen = dlen*8*2*2+8 ;
		if( pTimeData!=NULL )
		{
			psram_free(pTimeData);
		}
		pTimeData = (uint16_t*)psram_malloc(mlen);
		memset(pTimeData,0,mlen);
		sym = (lockData[8]<<8)|lockData[9];//sym
		guiBitLen = 0;
		for( i=0;i<dlen;i++ )
		{
			temp = lockData[13+i];
			for( b=0; b<8; b++ )
			{
				if( temp&0x80 )
				{
					*(pTimeData+guiBitLen) = (sym*2); guiBitLen++; // bit 1 high time
					*(pTimeData+guiBitLen) = sym; guiBitLen++;     // bit 1 low time
				}else
				{
					*(pTimeData+guiBitLen) = sym; guiBitLen++;     // bit 0 high time
					*(pTimeData+guiBitLen) = (sym*2); guiBitLen++; // bit 0 low time
				}
				temp <<= 1;
			}
		}
		*(pTimeData+guiBitLen) = sym; guiBitLen++; // bit 1 high time
		*(pTimeData+guiBitLen) = 4000; guiBitLen++; // bit 1 high time

		gucTxCnt = lockData[3];
		gucTxTime = get_user_timetick() ;
		gucTxStatus = 1;

		for( i=0;i<guiBitLen;i++ )
		{
			*(pTimeData+i) += (*(pTimeData+i)>>2);
		}
		set_timer_period( *(pTimeData+0) );
		guiTxBitIdx = 1;
		HAL_TIMER_Start(TIMERID);
	}else if( (gucTxStatus==0)&&gucShadingTxCnt&&get_timetick_span(guiShadingCtrlTime)>24 )
	{
		gucShadingTxCnt--;
		save_signal_data( 0x77,&shadingData[1],shadingData[0] );
		guiShadingCtrlTime = get_user_timetick();
	}
}

void timer_callback(void *arg)
{
	if( gucTxStatus )
	{
		if( guiTxBitIdx<guiBitLen )
		{
			if( gucTxStatus==1 ) //RF
			{
				if( guiTxBitIdx%2 )
				{
					RF_SEND_HIGH();
				}else
				{
					RF_SEND_LOW();
				}
			}else //IR
			{
				if( guiTxBitIdx%2 )
				{
					StartPwm();
				}else
				{
					StopPwm();
				}
			}
		}else if( gucTxCnt )
		{
			RF_SEND_LOW();
			StopPwm();
			gucTxCnt--;
			guiTxBitIdx = 0;
			if( gucTxCnt==0 )
			{
				gucTxStatus = 0;
				RF_SEND_LOW();
				StopPwm();
				if( gucLockTxCnt )
				{
					set_timer_period(0xFFFF);
					learn_gpio_control(rf_learn_on);
				}else
				{
					HAL_TIMER_Stop(TIMERID);
				}
				gucTxTime = get_user_timetick() ;
				signal_finish_flag=1;
				print_time();printf("signal finish..\n");
			}
		}else
		{
			gucTxStatus = 0;
			RF_SEND_LOW();
			StopPwm();
			if( gucLockTxCnt )
			{
				set_timer_period(0xFFFF);
				learn_gpio_control(rf_learn_on);
			}else
			{
				HAL_TIMER_Stop(TIMERID);
			}
			gucTxTime = get_user_timetick() ;
			signal_finish_flag=1;
			print_time();printf("signal finish..\n");
		}
		if( gucTxStatus && (pTimeData!=NULL) )
		{
			set_timer_period( *(pTimeData+guiTxBitIdx) );
		}
		guiTxBitIdx++;
	}else if( gucRfLearnEnable )
	{
		//printf("-");
	}else
	{
		if( pTimeData!=NULL )
		{
			psram_free( pTimeData );
			pTimeData = NULL;
		}
		RF_SEND_LOW();
		StopPwm();
		HAL_TIMER_Stop(TIMERID);
	}
}


void timer_init(void)
{
	HAL_Status status = HAL_ERROR;
	TIMER_InitParam param;

	param.arg = NULL;
	param.callback = timer_callback;
	param.cfg = HAL_TIMER_MakeInitCfg(TIMER_MODE_REPEAT,		/*timer mode*/
									TIMER_CLK_SRC_HFCLK,		/*HFCLOCK*/
									TIMER_CLK_PRESCALER_32);		/*CLK_PRESCALER*/
	param.isEnableIRQ = 1;
	param.period = (HFCLOCK / CLK_PRESCALER / 100);//10ms

	status = HAL_TIMER_Init(TIMERID, &param);
	if (status != HAL_OK)
	{
		printf("timer int error %d\n", status);
	}

	pwm_init();
	SetPwmFreq(38000);
	StopPwm();

	set_timer_period( 50000 );
	HAL_TIMER_Start(TIMERID);
}


