/*************************************************
 * evs_tone.h
 *
 * Created on: Jue 03 2020
 * Author: Adminstrator
 *************************************************/
#ifndef _EVS_TONE_H__
#define _EVS_TONE_H__
#include "includes.h"
#include "tone.h"

#define MAX_ITEM_CNT (256)
#define MAX_URL_LEN (64)

#define TONE_MAGIC  0xa5f75a00
#define TONE1_MAGIC 0xa5f75a01
#define USE_TINA_TONE_PLAYER

typedef struct {
	uint16_t tone_id;
	uint32_t tone_len;
	uint32_t tone_offset;
	char url[MAX_URL_LEN];
} tone_dsc_t;

typedef struct {
	uint16_t total_cnt;
	tone_dsc_t item[MAX_ITEM_CNT];
} tone_hdr_t;

void evs_tone_init();
tone_dsc_t *evs_get_tone_by_id(uint16_t tone_id);
char *get_tone_url(uint16_t tone_id);

#endif
