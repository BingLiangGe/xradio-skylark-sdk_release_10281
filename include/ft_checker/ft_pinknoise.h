#ifndef LISTENAI_FT_PINK_NOISE_H
#define LISTENAI_FT_PINK_NOISE_H

#include "ft_checker/ft_sinewave.h"

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

typedef struct ft_sine_wave_s ft_sine_wave_t;

ft_sine_wave_t *ft_pink_noise_create(ft_sine_wave_config_t *config);
const char *ft_pink_noise_get_buffer(ft_sine_wave_t *);
uint32_t ft_pink_noise_get_length(ft_sine_wave_t *);
void ft_pink_noise_destroy(ft_sine_wave_t *);

#endif
