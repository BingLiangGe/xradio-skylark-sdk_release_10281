/*
 * private_ring_buffer.h
 *
 *  Created on: 2023年3月17日
 *      Author: Administrator
 */

#ifndef PROJECT_USER_APP_LISTENAI_SDK_PRIVATE_RING_BUFFER_H_
#define PROJECT_USER_APP_LISTENAI_SDK_PRIVATE_RING_BUFFER_H_


#include <inttypes.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

//判断x是否是2的次方
#define is_power_of_2(x) ((x) != 0 && (((x) & ((x) - 1)) == 0))
//取a和b中最小值
#define min(a, b) (((a) < (b)) ? (a) : (b))

struct private_ring_buffer
{
	unsigned char *buffer; //缓冲区
	unsigned int size; //大小
	unsigned int in; //入口位置
	unsigned int out; //出口位置
};

//初始化缓冲区
struct private_ring_buffer* private_ring_buffer_init(unsigned char *buffer, unsigned int size);

//释放缓冲区
void private_ring_buffer_free(struct private_ring_buffer *ring_buf);

//缓冲区的长度
unsigned int __private_ring_buffer_len(const struct private_ring_buffer *ring_buf);

//从缓冲区中取数据
unsigned int __private_ring_buffer_get(struct private_ring_buffer *ring_buf, unsigned char * buffer, unsigned int size);

//向缓冲区中存放数据
unsigned int __private_ring_buffer_put(struct private_ring_buffer *ring_buf, unsigned char *buffer, unsigned int size);

unsigned int private_ring_buffer_len(const struct private_ring_buffer *ring_buf);

unsigned int private_ring_buffer_get(struct private_ring_buffer *ring_buf, unsigned char *buffer, unsigned int size);

unsigned int private_ring_buffer_put(struct private_ring_buffer *ring_buf, unsigned char *buffer, unsigned int size);


#endif /* PROJECT_USER_APP_LISTENAI_SDK_PRIVATE_RING_BUFFER_H_ */
