#define ONE_BATCH_SAMPLE	1600	//100ms (0.1*16000)	一次生成的采样点数

//结构定义----------------------------------------------------------------------------------------------------------------------
typedef struct obj_build_t
{
	//缓存
	short m_pBuf[ONE_BATCH_SAMPLE];

	//已经生成的采样数
	int m_nUsedSample;

	//扫频参数
	double m_dSweepK;
	double m_dTimeDelta;
}obj_build_t;



//接口--------------------------------------------------------------------------------------------------------------------

//创建
obj_build_t* AB_create(void* buf,int len);

//写数据
//每次生成100ms，即 3200个字节
//返回1 继续读取  
//返回0 生成完毕
//生成的内容在 handle->m_pBuf 中
int AB_read(obj_build_t *handle);
