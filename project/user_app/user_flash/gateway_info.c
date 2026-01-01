/*
 * gateway_info.c
 *
 *  Created on: 2022年12月15日
 *      Author: Administrator
 */
#include "user_flash.h"
#include "common/framework/sysinfo.h"

#define GW	0

const char gwProductId[] = "213350486";

#if (GW==1)
char gwMacAddress[13] = "7089f5a00000";
char gwSecret[33] = "a37233885b9448c2cbf8a94c57a28b73";
#else
char gwMacAddress[13] = {0};
char gwSecret[33] = {0};
#endif
char actualUserId[33] = {0};

int is_readgateway_info_ok(void)
{
    struct sysinfo *sysinfo = sysinfo_get();
	
	if((sysinfo->ds_param.flag==SYSINFO_PARAM_ENABLE)&&(sysinfo->sn_param.flag==SYSINFO_PARAM_ENABLE))
	{
		if(sysinfo->sn_param.sn == NULL)
			return 0;
		else
			return 1;
	}
	else
	{
		return 0;
	}

}

char* gataway_product_id(void)
{
	return gwProductId;
}

char* gateway_mac_address(void)
{
	if( gwMacAddress[0]==0 )
	{
		struct sysinfo *sysinfo = sysinfo_get();

		if(sysinfo!=NULL)
		{
			if( strlen( sysinfo->sn_param.sn ) )
			{
				memcpy(gwMacAddress,sysinfo->sn_param.sn,12);
				printf("mac:%s\n",gwMacAddress);
			}
		}
	}
	return gwMacAddress;
}

char* gateway_secret(void)
{
	if( gwSecret[0]==0 )
	{
		struct sysinfo *sysinfo = sysinfo_get();

		if(sysinfo!=NULL)
		{
			if( strlen( sysinfo->ds_param.ds ) )
			{
				memcpy( gwSecret,sysinfo->ds_param.ds,32 );
				printf("secret:%s\n",gwSecret);
			}
		}
	}
	return gwSecret;
}

void set_actual_userId(char *usrId)
{
	if( actualUserId[0]==0 )
	{
		uint8_t dataLen = 0;
		read_key( "USID",(uint8_t*)actualUserId, dataLen );
	}
	if( strcmp(actualUserId,usrId )!=0 )
	{
		memcpy(actualUserId,usrId,32);
		write_key( "USID",actualUserId,32 );
	}
}
char* get_actual_userId(void)
{
#if 1
 if( actualUserId[0]==0 )
 {
  uint8_t dataLen = 0;
  read_key( "USID",(uint8_t*)actualUserId, dataLen );
 }
#else
 char buf[33]="e10adc3949ba59abbe56e057f20f883e";
    memset(actualUserId, '\0', 33);
 memcpy(actualUserId,buf,32);
#endif
 return actualUserId;
}
/*
char* get_actual_userId(void)
{
	if( actualUserId[0]==0 )
	{
		uint8_t dataLen = 0;
		read_key( "USID",(uint8_t*)actualUserId, dataLen );
	}
	return actualUserId;
}
*/
char testSysInfo(void)
{
    /*struct sysinfo *sysinfo = sysinfo_get();
  	if (sysinfo == NULL) {
  		printf("sysinfo null %p\n", sysinfo);
  		return -1;
  	}
  	if(sysinfo->did_param.flag==SYSINFO_PARAM_ENABLE)
  	{
  	    printf("sysinfo did : %s\n",sysinfo->did_param.did);
  	}
  	else
    {
        printf("read sysinfo did error\n");
    }*/



/*
  	if(sysinfo->did_param.flag == SYSINFO_PARAM_ENABLE)
  	{
  		strncpy(p_master_meta->device_name, sysinfo->did_param.did, SYSINFO_DID_LEN_MAX);
  	}
  	else
  	{
  		sprintf(p_master_meta->device_name, "%02x%02x%02x%02x%02x%02x", sysinfo->mac_addr[0], sysinfo->mac_addr[1],
  				sysinfo->mac_addr[2], sysinfo->mac_addr[3], sysinfo->mac_addr[4], sysinfo->mac_addr[5]);
  	}
  	if(sysinfo->ds_param.flag==SYSINFO_PARAM_ENABLE)
  	{
  		strncpy(p_master_meta->device_secret, sysinfo->ds_param.ds, SYSINFO_DS_LEN_MAX);
  	}
  	else
  	{
  	    p_master_meta->device_secret[0] = '\0';
  	}
 */
	return 0;
}
