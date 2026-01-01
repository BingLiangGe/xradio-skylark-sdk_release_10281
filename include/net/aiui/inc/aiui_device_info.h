#ifndef __AIUI_DEVICE_INFO_H__
#define __AIUI_DEVICE_INFO_H__

//hotel data separate
//#define hotel_data_separate
//#define test_data_separate

//Jeff update 
#if 1
extern char *gateway_get_device_id(void);
static inline const char *aiui_get_auth_id()
{
    uint8_t index=0;
	uint8_t len = strlen(gateway_get_device_id());
	char  *dev_auth_id=NULL;
	
	dev_auth_id = (char *)malloc(sizeof(char)*33);
    memcpy(dev_auth_id,gateway_get_device_id(),len);
	for(index = len; index < 32 ; index++)
	{
		dev_auth_id[index]= 54;
	}
	dev_auth_id[32]='\0';
    return dev_auth_id;

}
#else
//Jeff update 
extern char *gateway_get_device_id(void);
static inline const char *aiui_get_auth_id()
{
    uint8_t index=0;
	uint8_t len = strlen(gateway_get_device_id());
	char  dev_auth_id[36]={0};
	
    memcpy(dev_auth_id,gateway_get_device_id(),len);
	for(index = len; index < 32 ; index++)
	{
		dev_auth_id[index]= 48;
	}
    return dev_auth_id;

}
#endif

/**
    以下宏在应用上线之前，需要替换成自己的相关信息
*/
// appid appkey:在aiui.xfyun.cn  我的应用->应用信息中查询
#ifdef hotel_data_separate
#define AIUI_APP_ID  "7d466839"//"01b62086"//88ffd758"//7e90d63e"//
#define AIUI_APP_KEY "31a1aeeda018b144d2217e2178151191"//"490986e05a49c7d07f226e8b2e0a6800"//a82f8e9716f060c533f5c3ecd1d24476"//f9ac9848c9ffce81118ac1bcc803e58f"//

// accountkey namespace: 在技能工作室->我的实体->动态密钥中查询
#define AIUI_ACCOUNT_KEY "NDMwZGViZDU2ZTVmZTIyYjFjNjEwZjlm"//"0b7a6143717b4d5bb74aa89d821d07a1"//d5c3e424d8274da0b6054f4fa0b311f7"
#define AIUI_NAMESPACE   "OS14584510905"//OS11933239097"
#elif defined(test_data_separate)
#define AIUI_APP_ID  "01b62086"//88ffd758"//7e90d63e"//
#define AIUI_APP_KEY "490986e05a49c7d07f226e8b2e0a6800"//a82f8e9716f060c533f5c3ecd1d24476"//f9ac9848c9ffce81118ac1bcc803e58f"//

// accountkey namespace: 在技能工作室->我的实体->动态密钥中查询
#define AIUI_ACCOUNT_KEY "0b7a6143717b4d5bb74aa89d821d07a1"//d5c3e424d8274da0b6054f4fa0b311f7"
#define AIUI_NAMESPACE   "OS14584510905"//OS11933239097"
#else
#define AIUI_APP_ID  "f8ab94dd"//7e90d63e"//
#define AIUI_APP_KEY "9cabc6200ddbb2cfab9678ef7d2e1e6f"//f9ac9848c9ffce81118ac1bcc803e58f"//

// accountkey namespace: 在技能工作室->我的实体->动态密钥中查询
#define AIUI_ACCOUNT_KEY "8b2282b94b9944d69a5b3cd2a408659b"
#define AIUI_NAMESPACE   "OS11933239097"
#endif
// authid: 用户唯一ID（32位字符串，包括英文小写字母与数字，开发者需保证该值与终端用户一一对应）
#define AIUI_AUTH_ID aiui_get_auth_id()//"20230313103743687610268850630656"//get_actual_userId()///"7089f5000e5b00000000000000000000"//"20230112104418665868653421441024"//

//音频采样率
#define AIUI_AUDIO_SAMPLE 16000

// 如果是是按键开启录音，抬起停止录音模式，注释此宏.
//#define AIUI_OPEN_VAD

#endif    // __AIUI_DEVICE_INFO_H__
