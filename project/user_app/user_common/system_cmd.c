/*
 * system_cmd.c
 *
 *  Created on: 2023年3月10日
 *      Author: Administrator
 */
#include "user_common.h"
#include "common/framework/sysinfo.h"
#include "common/cmd/cmd.h"
#include "efpg/efpg.h"

typedef struct {
	int argc;
	char *argv[6];
} CMD_ARG;

int htoii(char s[])
{
	int i;
	int n = 0;
	if (s[0] == '0' && (s[1]=='x' || s[1]=='X')) {
		i = 2;
	} else {
		i = 0;
	}
	for (; (s[i] >= '0' && s[i] <= '9') || (s[i] >= 'a' && s[i] <= 'z') || (s[i] >='A' && s[i] <= 'Z');++i) {
		if (tolower(s[i]) > '9') {
			n = 16 * n + (10 + tolower(s[i]) - 'a');
		} else {
			n = 16 * n + (tolower(s[i]) - '0');
		}
	}
	return n;
}

static enum cmd_status cmd_system_sysinfo_mac_exec(char *cmd)
{
	CMD_ARG arg = {0};
	arg.argc = cmd_parse_argv(cmd, arg.argv, cmd_nitems(arg.argv));
	if (arg.argc < 2) {
		CMD_ERR("invalid index\n");
		return CMD_STATUS_INVALID_ARG;
	}

  if(strcmp(arg.argv[0],"set")==0)
  {
      	// mac check
    	int i = 0;
    	char *mac = arg.argv[1];
    	printf("strlen(mac)=%d\n", strlen(mac));
    	// mac data
    	uint8_t w_mac[SYSINFO_MAC_ADDR_LEN] = {0};
    	uint8_t index_mac[2] = {0};
    	if (12 == strlen(mac))
    	{
    		for (i = 0; i < SYSINFO_MAC_ADDR_LEN; i++)
    		{
    			memcpy(index_mac, mac + (2 * i), 2);
    			w_mac[i] = htoii(index_mac);
    		}
    	} else if (17 == strlen(mac))
    	{
    		for (i = 0; i < SYSINFO_MAC_ADDR_LEN; i++)
    		{
    			memcpy(index_mac, mac + (3 * i), 2);
    			w_mac[i] = htoii(index_mac);
    		}
    	} else
    	{
    		//CMD_ERR("invalid mac format %s\n", mac);
    		return CMD_STATUS_FAIL;
    	}
    	printf("w_mac: %02x:%02x:%02x:%02x:%02x:%02x\n", w_mac[0], w_mac[1], w_mac[2], w_mac[3],w_mac[4], w_mac[5]);

    	struct sysinfo *sysinfo = sysinfo_get();
    	if (sysinfo == NULL)
    	{
    		//CMD_ERR("sysinfo %p\n", sysinfo);
    		return CMD_STATUS_FAIL;
    	}
    	for (i = 0; i < SYSINFO_MAC_ADDR_LEN; i++)
    	{
    		sysinfo->mac_addr[i] = (uint8_t)w_mac[i];
    	}
    	sysinfo_save();
	}
	return CMD_STATUS_OK;
}

static enum cmd_status cmd_system_sysinfo_sn_exec(char *cmd)
{
	CMD_ARG arg = {0};
	arg.argc = cmd_parse_argv(cmd, arg.argv, cmd_nitems(arg.argv));
	if (arg.argc < 1)
	{
		CMD_ERR("invalid index\n");
		return CMD_STATUS_INVALID_ARG;
	}
  if(strcmp(arg.argv[0],"set")==0)
  {
      if (arg.argc < 2)
      {
        CMD_ERR("invalid index\n");
        return CMD_STATUS_INVALID_ARG;
      }
    	char *w_sn = arg.argv[1];
    	printf("strlen(w_sn)=%d->%s\n", strlen(w_sn),w_sn);
    	if (SYSINFO_SN_LEN_MAX < strlen(w_sn))
    	{
    		CMD_ERR("invalid did: %s\n", w_sn);
    		return CMD_STATUS_INVALID_ARG;
    	}

    	struct sysinfo *sysinfo = sysinfo_get();
    	if (sysinfo == NULL)
    	{
    		CMD_ERR("sysinfo %p\n", sysinfo);
    		return CMD_STATUS_FAIL;
    	}
    	memset(sysinfo->sn_param.sn, 0, SYSINFO_SN_LEN_MAX);
    	memcpy(sysinfo->sn_param.sn, w_sn, strlen(w_sn));
    	sysinfo->sn_param.flag = SYSINFO_PARAM_ENABLE;
    	sysinfo_save();
  }
  else  if(strcmp(arg.argv[0],"get")==0)
  {
      struct sysinfo *sysinfo = sysinfo_get();
    	if (sysinfo == NULL) {
    		CMD_ERR("sysinfo %p\n", sysinfo);
    		return CMD_STATUS_FAIL;
    	}
    	if(sysinfo->sn_param.flag=SYSINFO_PARAM_ENABLE)
    	{
    	    printf("sysinfo sn : %s\n",sysinfo->sn_param.sn);
    	}
    	else
    	{
		  printf("read sysinfo sn error\n");
    	}
  }
	return CMD_STATUS_OK;
}

static enum cmd_status cmd_system_sysinfo_ds_exec(char *cmd)
{
	CMD_ARG arg = {0};
	arg.argc = cmd_parse_argv(cmd, arg.argv, cmd_nitems(arg.argv));
	if (arg.argc < 1)
	{
		CMD_ERR("invalid index\n");
		return CMD_STATUS_INVALID_ARG;
	}
	if(strcmp(arg.argv[0],"set")==0)
	{
		if (arg.argc < 2)
		{
			CMD_ERR("invalid index\n");
			return CMD_STATUS_INVALID_ARG;
		}
		char *w_ds = arg.argv[1];
		printf("strlen(w_ds)=%d\n", strlen(w_ds));
		if (SYSINFO_DS_LEN_MAX < strlen(w_ds))
		{
			CMD_ERR("invalid did: %s\n", w_ds);
			return CMD_STATUS_INVALID_ARG;
		}

		struct sysinfo *sysinfo = sysinfo_get();
		if (sysinfo == NULL)
		{
			CMD_ERR("sysinfo %p\n", sysinfo);
			return CMD_STATUS_FAIL;
		}
		//memset(sysinfo->ds_param.ds, 0, SYSINFO_DS_LEN_MAX);
		memset(sysinfo->ds_param.ds, 0, 12);
		memcpy(sysinfo->ds_param.ds, w_ds, strlen(w_ds));
		sysinfo->ds_param.flag = SYSINFO_PARAM_ENABLE;
		//sysinfo_save();
	}else if(strcmp(arg.argv[0],"get")==0)
	{
		struct sysinfo *sysinfo = sysinfo_get();
		if (sysinfo == NULL)
		{
			CMD_ERR("sysinfo %p\n", sysinfo);
			return CMD_STATUS_FAIL;
		}
		if(sysinfo->ds_param.flag=SYSINFO_PARAM_ENABLE)
		{
			printf("sysinfo did : %s\n",sysinfo->ds_param.ds);
		}else
		{
			printf("read sysinfo did error\n");
		}
	}
	return CMD_STATUS_OK;
}

static const struct cmd_data system_sysinfo_cmds[] = {
		//{"mac", cmd_system_sysinfo_mac_exec},
		{"sn", cmd_system_sysinfo_sn_exec},
		{"ds", cmd_system_sysinfo_ds_exec},

		//{"did", cmd_listenai_sysinfo_did_exec},
		//{"clear", cmd_listenai_sysinfo_clear_exec},
		// {"csk_version", cmd_listenai_soft_version_exec},
		//{"all_version", cmd_listenai_all_version_exec},
		//{"cst_kw", cmd_listenai_cst_kw_exec},
};

enum cmd_status cmd_system_sysinfo_exec(char *cmd)
{
	return cmd_exec( cmd, system_sysinfo_cmds, cmd_nitems(system_sysinfo_cmds) );
}

uint16_t read_hw_version()
{
    uint8_t ver;
    uint16_t res;
    if(efpg_read_user_area(0,8,&ver)==EFPG_ACK_OK)
    {
       return ((ver&0xe0)>>5)<<8|(ver&0x1f);
    }
    return 0;
}

void write_hw_version(uint16_t version)
{
    uint8_t hw_ver=((((version&0xff00)>>8)<<5)|version&0x1f);
    efpg_write_user_area(0,8,&hw_ver);
}

enum cmd_status cmd_hw_ver_exec(char *cmd)
{
    int argc;
    char *argv[2];
    argc = cmd_parse_argv(cmd, argv, cmd_nitems(argv));

  	if (argc < 1) {
  			CMD_ERR("invalid index\n");
  		return CMD_STATUS_INVALID_ARG;
  	}
  	if(strcmp(argv[0],"get")==0)
  	{
        uint16_t hw_ver=read_hw_version();
        CMD_SYSLOG("Hardware version is %d.%d\n",(hw_ver&0xff00)>>8,(hw_ver&0xff));
  	  return CMD_STATUS_OK;
  	}
  	else if(strcmp(argv[0],"set")==0)
  	{
  	  uint8_t major_ver,minor_ver;

  	  sscanf(argv[1],"%d.%d",&major_ver,&minor_ver);

      if((major_ver>7)||(minor_ver>31))
      {
          CMD_ERR("Error setting hardware version\n");
      }
      else
      {
          //extern uint16_t write_hw_version(uint16_t version);
          uint16_t hw_ver=((major_ver<<8)+minor_ver);
          //printf("hw ver=%02x\n",hw_ver);
          write_hw_version(hw_ver);
      }

  	  return CMD_STATUS_OK;
  	}
}
//enum cmd_status cmd_hw_ver_exec(char *cmd)
//{"hw_ver",  cmd_hw_ver_exec,    CMD_DESC("")},






