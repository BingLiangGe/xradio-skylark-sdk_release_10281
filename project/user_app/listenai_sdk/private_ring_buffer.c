/*
 * private_ring_buffer.c
 *
 *  Created on: 2023年3月17日
 *      Author: Administrator
 */

#include <inttypes.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include "private_ring_buffer.h"
#include "driver/chip/psram/psram.h"

//初始化缓冲区
struct private_ring_buffer* private_ring_buffer_init(unsigned char *buffer, unsigned int size)
{
	struct private_ring_buffer *ring_buf = NULL;
	if (!buffer)
		return ring_buf;
	if (!is_power_of_2(size)) {
		printf("size must be power of 2.\n");
		return ring_buf;
	}
	ring_buf = (struct private_ring_buffer *)psram_malloc(sizeof(struct private_ring_buffer));
  if (!ring_buf) {
		printf("Failed to psram_malloc memory");
		return ring_buf;
	}
	memset(ring_buf, 0, sizeof(struct private_ring_buffer));
	ring_buf->buffer = buffer;
	ring_buf->size = size;
	ring_buf->in  = 0;
	ring_buf->out = 0;
	return ring_buf;
}

//释放缓冲区
void private_ring_buffer_free(struct private_ring_buffer *ring_buf)
{
    if (ring_buf) {
	    if (ring_buf->buffer) {
  			psram_free(ring_buf->buffer);
  			ring_buf->buffer = NULL;
	    }
	    psram_free(ring_buf);
	    ring_buf = NULL;
	}
}

//缓冲区的长度
unsigned int __private_ring_buffer_len(const struct private_ring_buffer *ring_buf)
{
    return (ring_buf->in - ring_buf->out);
}

//从缓冲区中取数据
unsigned int __private_ring_buffer_get(struct private_ring_buffer *ring_buf, unsigned char * buffer, unsigned int size)
{
	if (!ring_buf || !buffer)
		return 0;
    unsigned int len = 0;
    size  = min(size, ring_buf->in - ring_buf->out);
    /* first get the data from fifo->out until the end of the buffer */
    len = min(size, ring_buf->size - (ring_buf->out & (ring_buf->size - 1)));
    memcpy(buffer, ring_buf->buffer + (ring_buf->out & (ring_buf->size - 1)), len);
    /* then get the rest (if any) from the beginning of the buffer */
    memcpy(buffer + len, ring_buf->buffer, size - len);
    ring_buf->out += size;
    return size;
}

//向缓冲区中存放数据
unsigned int __private_ring_buffer_put(struct private_ring_buffer *ring_buf, unsigned char *buffer, unsigned int size)
{
	  if (!ring_buf || !buffer)
		  return 0;
    unsigned int len = 0;
    size = min(size, ring_buf->size - ring_buf->in + ring_buf->out);
    /* first put the data starting from fifo->in to buffer end */
    len = min(size, ring_buf->size - (ring_buf->in & (ring_buf->size - 1)));
    memcpy(ring_buf->buffer + (ring_buf->in & (ring_buf->size - 1)), buffer, len);
    /* then put the rest (if any) at the beginning of the buffer */
    memcpy(ring_buf->buffer, buffer + len, size - len);
    ring_buf->in += size;
    return size;
}

unsigned int private_ring_buffer_len(const struct private_ring_buffer *ring_buf)
{
    unsigned int len = 0;
    len = __private_ring_buffer_len(ring_buf);
    return len;
}

unsigned int private_ring_buffer_get(struct private_ring_buffer *ring_buf, unsigned char *buffer, unsigned int size)
{
    unsigned int ret;
    ret = __private_ring_buffer_get(ring_buf, buffer, size);
    //buffer中没有数据
    if (ring_buf->in == ring_buf->out)
      ring_buf->in = ring_buf->out = 0;
    return ret;
}

unsigned int private_ring_buffer_put(struct private_ring_buffer *ring_buf, unsigned char *buffer, unsigned int size)
{
    unsigned int ret;
    ret = __private_ring_buffer_put(ring_buf, buffer, size);
    return ret;
}






