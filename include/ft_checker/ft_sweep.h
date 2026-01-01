#ifndef LISTENAI_FT_SWEEP_H
#define LISTENAI_FT_SWEEP_H

#include "ft_checker/ft_sinewave.h"

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

typedef struct ft_sine_wave_s ft_sine_wave_t;

ft_sine_wave_t *ft_sweep_create(ft_sine_wave_config_t *config);
const char *ft_sweep_get_buffer(ft_sine_wave_t *);
uint32_t ft_sweep_get_length(ft_sine_wave_t *);
void ft_sweep_destroy(ft_sine_wave_t *);

#endif
