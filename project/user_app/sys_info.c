/*
 * sys_info.c
 *
 *  Created on: 2023年2月16日
 *      Author: Administrator
 */
#include "includes.h"

#define PRCM_CPU_IS_WATCHDOG_ALL_RST_BIT        HAL_BIT(8)
#define PRCM_CPU_IS_PMU_RST_BIT                 HAL_BIT(1)
#define PRCM_CPU_IS_PWRON_RST_BIT               HAL_BIT(0)

/* bit field definition of PRCM->WLAN_HIF_OVERRIDE_CTRL */
#define PRCM_WLAN_IRQ_OVR_HIF_BIT               HAL_BIT(7)
#define PRCM_WLAN_WUP_OVR_HIF_BIT               HAL_BIT(6)
#define PRCM_WLAN_RESET_CPU_OVR_HIF_BIT         HAL_BIT(5)
#define PRCM_WLAN_DISABLE_CPU_CLK_OVR_HIF_BIT   HAL_BIT(4)
#define PRCM_WLAN_WUP_BIT                       HAL_BIT(2)
#define PRCM_WLAN_RESET_CPU_BIT                 HAL_BIT(1)
#define PRCM_WLAN_DISABLE_CPU_CLK_BIT           HAL_BIT(0)

#define SYS_REBOOT_FLAG		0x57444753	/*ascii: WDGS ---> watchdog soc reset*/
#define SYS_CPU_RST_FLAG	0x57444743	/*ascii: WDGC ---> watchdog cpu reset*/
#define SYS_NVIC_RST_FLAG	0x4E564943	/*ascii: NVIC ---> NVIC cpu reset*/

#define PRCM_CPU_IS_WATCHDOG_CPU_RST_SHIFT      9
#define PRCM_CPU_IS_WATCHDOG_CPU_RST_MASK       (0x3U << PRCM_CPU_IS_WATCHDOG_CPU_RST_SHIFT)

static SystemStartupState startup_state = SYS_POWERON;


SystemStartupState SysGetStartupState(void)
{
	return startup_state;
}

void SysStartupStateInit(void)
{
	uint32_t rstSrc = HAL_PRCM_GetResetSource();
	uint32_t rstFlag = HAL_PRCM_GetCPUABootArg();
	if((rstSrc & PRCM_CPU_IS_PWRON_RST_BIT) != 0) {
		startup_state = SYS_POWERON;
	} else if((rstSrc & PRCM_CPU_IS_WATCHDOG_ALL_RST_BIT) != 0) {
		if(rstFlag == SYS_REBOOT_FLAG) {
			startup_state = SYS_REBOOT;
		} else {
			startup_state = SYS_WATCHDOG_CHIP_RST;
		}
	} else if((rstSrc & PRCM_CPU_IS_WATCHDOG_CPU_RST_MASK) != 0) {
		if(rstFlag == SYS_CPU_RST_FLAG) {
			startup_state = SYS_CPU_RST;
		} else {
			startup_state = SYS_WATCHDOG_CPU_RST;
		}
	} else {
		if(rstFlag == SYS_NVIC_RST_FLAG) {
			startup_state = SYS_NVIC_RST;
		} else {
			startup_state = SYS_HIBERNATION;
		}
	}
	HAL_PRCM_SetCPUABootArg(0x0);
	HAL_PRCM_ClrResetSource();
}

uint8_t is_power_on(void)
{
	if( startup_state==SYS_POWERON )
	{
		return 1;
	}
	return 0;
}












