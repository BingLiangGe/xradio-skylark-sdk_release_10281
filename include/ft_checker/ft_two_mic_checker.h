//#include <stdio.h>
#include "stdbool.h"

//阈值--------------------------------------------------------------------------------------------------------------------------；
#define NOISE_DB_MIC 26  //麦克风谐波能量上限	20 * log10(0.05)
#define NOISE_DB_REF 40  //参考信号谐波能量上限	20 * log10(0.01)
#define DELTA_SINALE_WAVE 2  //能量范围波动，单位DB
#define MIC_CUR_V -6  // mic最大能量
#define MIC_SILENCE -15  // mic最小能量
#define REF_CUR_V -6  // ref最大能量
#define REF_SILENCE -20  // ref最小能量
#define DELTA_MAXMIN_WAVE 1.5  //双麦能量一致性的容忍差值，单位DB
#define SAOPING_FREQ_SD 10  //扫频信号的标准差最大阈值
#define SAOPING_DISTANCE_SD 25  //扫频信号的离均值的最大差距
#define SAOPING_HIGNFREQATT_SD 20  //扫频信号的高频衰减
#define ELECTRIC_DELTA (8.0)  //电流音检测变化
#define ELECTRIC_COUNT 2  //电流音个数

//常量定义----------------------------------------------------------------------------------------------------------------------
#define TARGET_FREQ 1000  //录音正弦波频率
#define ONE_SAMPLING 4  //四个字节
#define SAMPLE_RATE 16000  //采样率
#define FFT_SIZE 512  //快速傅里叶变化用的一帧数据大小
#define FFT_SHIFT FFT_SIZE
#define PI 3.14159265358979323846
#define MAX_DB_WEIGHT 32768.0
#define TARGET_INDEX (TARGET_FREQ * FFT_SIZE) / SAMPLE_RATE  //标准频率对应的FFT后的位置

#define MIC_NUM 2
#define REF_NUM 2
#define CHANNEL_NUM (MIC_NUM + REF_NUM)  // mic数和参考信号数目

#define ONE_BATCH_BYTE (FFT_SHIFT * ONE_SAMPLING * CHANNEL_NUM)  //一次使用的大小
#define RESULT_BUF_BYTE 1024  //日志大小
#define CAL_BUF_SIZE 7168  //(FFT_SIZE * sizeof(float) * 3.5)		//计算用缓存大小

#define LEVEL_1_BEGIN (2.5 * SAMPLE_RATE * ONE_SAMPLING * CHANNEL_NUM)
#define LEVEL_1_END (4.5 * SAMPLE_RATE * ONE_SAMPLING * CHANNEL_NUM)

#define LEVEL_2_BEGIN ((8 + 0.064) * SAMPLE_RATE * ONE_SAMPLING * CHANNEL_NUM)
#define LEVEL_2_END ((18 + 0.064) * SAMPLE_RATE * ONE_SAMPLING * CHANNEL_NUM)

#define LEVEL_3_BEGIN ((21 + 0.064) * SAMPLE_RATE * ONE_SAMPLING * CHANNEL_NUM)
#define LEVEL_3_END ((31 + 0.064) * SAMPLE_RATE * ONE_SAMPLING * CHANNEL_NUM)

#define LEVEL_4_BEGIN ((31 + 0.128) * SAMPLE_RATE * ONE_SAMPLING * CHANNEL_NUM)
#define LEVEL_4_END ((32 - 0.128) * SAMPLE_RATE * ONE_SAMPLING * CHANNEL_NUM)

#define TOTAL_NEED_BYTE (LEVEL_4_END + ONE_BATCH_BYTE * 5)
#define XUEBO_LENGTH 122  //(LEVEL_2_END - LEVEL_2_BEGIN) / ONE_BATCH_BYTE

//结构定义----------------------------------------------------------------------------------------------------------------------
// mic数据
typedef struct obj_mic_t {
	//谐波
	float m_fTargetValue;
	float m_fNoiseValue_ji;
	float m_fNoiseValue_ou;

	//分贝
	float m_fMaxDB;
	float m_fMinDB;
	float m_fAvgDB;

	//最大频率
	int m_nMaxFreq;

	//缓存
	float m_pFreqBuf[FFT_SHIFT / 2];

	float m_pDataBuf[XUEBO_LENGTH];
	float m_pXueBoBuf[XUEBO_LENGTH];
	int m_nXueBoIndex;

} obj_mic_t;

// ref数据
typedef struct obj_ref_t {
	//谐波
	float m_fTargetValue;
	float m_fNoiseValue_ji;
	float m_fNoiseValue_ou;

	//分贝
	float m_fMaxDB;
	float m_fMinDB;
	float m_fAvgDB;
} obj_ref_t;

typedef struct obj_checker_t {
	// mic
	obj_mic_t m_pMicObj[MIC_NUM];

	// ref
	obj_ref_t m_pRefObj[REF_NUM];

	//返回结果
	bool m_result;
	char m_pResult1[RESULT_BUF_BYTE];
	char m_pResult2[RESULT_BUF_BYTE];
	char m_pResult3[RESULT_BUF_BYTE / 2];
	char m_pResult4[RESULT_BUF_BYTE / 2];

	//计算用缓存
	float m_pCalBuf[CAL_BUF_SIZE];

	//窗
	// float	m_pHanmingWin[FFT_SIZE];
	char m_pNum[5];

	//实际用的数据量
	int m_nUsedByte;

	// level
	int m_nLevelType;

	int m_nCalLevel_1;
	int m_nCalLevel_2;
	int m_nCalLevel_3;
	int m_nCalLevel_4;

	//是否检测到开始
	int m_nBeginCheck;
	int m_nLastFreq;

	//测试
	// FILE *fp;

} obj_checker_t;

//接口--------------------------------------------------------------------------------------------------------------------

//创建
obj_checker_t *TMC_create(void *buf, int len);

//写数据
//每次写入一帧，即 512*4*4=8192个字节
//返回1 继续写入
//返回0 数据量已足够可以去结果
//生成的内容在 handle->m_pResult 中
int TMC_write(obj_checker_t *handle, void *data, int len);
