#ifndef SAMPLER_H
#define SAMPLER_H
#include <stdint.h>

void sampler_init(uint32_t now);
void sampler_restart(uint32_t now);                 /* re-time from now (after interval change) */
int  sampler_step(uint32_t now, int16_t *value);    /* returns 1 and the averaged value when a sample was taken */

#endif
