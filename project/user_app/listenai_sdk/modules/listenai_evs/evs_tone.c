/*************************************************
 * evs_tone.c
 *
 * Created on: Jue 03 2020
 * Author: Adminstrator
 *************************************************/
#include "evs_tone.h"
#include "image/image.h"
#include "driver/chip/hal_flash.h"
#include "evs_utils.h"
//#include "evs_opts.h"

#define TONE_LOG LISTEN_LOG
#define TONE_LOGE LISTEN_LOGE
#define TONE_LOGD LISTEN_LOGD
#define TONE_APP_ASSERT LISTEN_APP_ASSERT

#define USE_TINA_TONE_PLAYER

#define MFLASH 0
#define BIN_HEADER 64
#define TONE_URL_MAX_LEN 15
#define FLASH_START_ADDR (0x00400000)
#define FLASH_END_ADDR (0x00400000 + 8 * 1024 * 1024)

static tone_hdr_t t_tone_hdr __attribute__((section (".psram_bss"))) = {0};
static tone_hdr_t *g_tone_hdr __attribute__((section (".psram_bss"))) = NULL;
//static char url[TONE_URL_MAX_LEN] __attribute__((section (".psram_bss"))) = {0};

void evs_tone_init()
{
	if (!g_tone_hdr)
		g_tone_hdr = &t_tone_hdr;
	else
		return;

	uint32_t *p_buf_len = NULL;
	if (g_tone_hdr) {
		uint32_t tone_offset = image_get_section_addr(TONE_MAGIC);
		if ((FLASH_START_ADDR + tone_offset) < FLASH_START_ADDR ||
				(FLASH_START_ADDR + tone_offset) >= FLASH_END_ADDR) {

			//TONE_LOGE("not at flash.@tone_offset=%d\n", tone_offset);
			g_tone_hdr = NULL;
			return;
		}

		//获取tone的个数
		uint16_t buf[1] = {0};
		tone_offset += BIN_HEADER;
		HAL_Status sta = HAL_Flash_Read(MFLASH, tone_offset, (uint8_t *)buf, sizeof(buf));
		if (HAL_OK != sta) {
			//TONE_LOGE("HAL_Flash_Read error.@sta=%d\n", sta);
			g_tone_hdr = NULL;
			return;
		}

		g_tone_hdr->total_cnt = buf[0];
		uint32_t buf_len = buf[0] * sizeof(uint32_t);
		p_buf_len = (uint32_t *)evs_malloc(buf_len);
		if (NULL == p_buf_len) {
			//TONE_LOGE("malloc()failed no mem...\n");
			g_tone_hdr = NULL;
			return;
		}

		//此时取tone.bin的头信息;
		tone_offset += sizeof(buf);
		sta = HAL_Flash_Read(MFLASH, tone_offset, (uint8_t *)p_buf_len, buf_len);
		if (HAL_OK != sta) {
			//TONE_LOGE("HAL_Flash_Read error.@sta=%d\n", sta);
			g_tone_hdr = NULL;
			goto TONE_ERR;
		}

		tone_offset += buf_len;
    int i;
		for ( i = 0; i < g_tone_hdr->total_cnt; i++) {
			g_tone_hdr->item[i].tone_id = i;
			g_tone_hdr->item[i].tone_len = p_buf_len[i];
			g_tone_hdr->item[i].tone_offset = tone_offset;
			tone_offset += g_tone_hdr->item[i].tone_len;
			//拼接成 flash://0?addr=1048640&length=363750
			sprintf(g_tone_hdr->item[i].url, "flash://0?addr=%d&length=%d",
					g_tone_hdr->item[i].tone_offset, g_tone_hdr->item[i].tone_len);
		}
	}
TONE_ERR:
	if (p_buf_len) {
		evs_free(p_buf_len);
		p_buf_len = NULL;
	}
}

tone_dsc_t *evs_get_tone_by_id(uint16_t tone_id)
{
	evs_tone_init();
	tone_dsc_t *item = NULL;
	if (g_tone_hdr && g_tone_hdr->item) {
		//TONE_APP_ASSERT(tone_id <= g_tone_hdr->total_cnt, "[TONE]ID(%d) != total_cnt(%d)", tone_id,g_tone_hdr->total_cnt);

		item = &g_tone_hdr->item[tone_id];
		//TONE_APP_ASSERT(item->tone_len > 0, "[TONE]item(%d)len[%d]", tone_id, item->tone_len);
	}
	return item;
}

char *get_tone_url(uint16_t tone_id)
{
#ifdef USE_TINA_TONE_PLAYER
	tone_dsc_t *dsc_t = evs_get_tone_by_id(tone_id);
	if (dsc_t)
		return dsc_t->url;
	else
		return NULL;
#else
	memset(url, 0, TONE_URL_MAX_LEN);
	sprintf(url, "flash://id=%d", tone_id);
	return url;
#endif
}
