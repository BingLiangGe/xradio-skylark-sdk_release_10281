#ifndef LISTENAI_FT_SINE_WAVE_H
#define LISTENAI_FT_SINE_WAVE_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

typedef struct {
	uint8_t channels;
	uint32_t sample_rate;
	float frequency;
	float amplitude;
	float length;
} ft_sine_wave_config_t;

typedef struct ft_sine_wave_s ft_sine_wave_t;

ft_sine_wave_t *ft_sine_wave_create(ft_sine_wave_config_t *config);
const char *ft_sine_wave_get_buffer(ft_sine_wave_t *);
uint32_t ft_sine_wave_get_length(ft_sine_wave_t *);
void ft_sine_wave_destroy(ft_sine_wave_t *);

bool ft_check_sine_wave(const char *audio, int len);

#endif
