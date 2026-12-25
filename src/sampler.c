#include <stdint.h>
#include "board.h"
#include "periodic.h"
#include "sampler.h"
#include "settings.h"

#define WINDOW 8u

static uint16_t win[WINDOW];
static unsigned count;
static unsigned next_idx;
static periodic_t timer;

void sampler_init(uint32_t now)
{
    count = 0;
    next_idx = 0;
    periodic_rearm_start(&timer, now);
}

void sampler_restart(uint32_t now)
{
    periodic_rearm_start(&timer, now);
}

int sampler_step(uint32_t now, int16_t *value)
{
    if (!periodic_rearm_due(&timer, now, (uint32_t)settings_get(SET_INTERVAL))) return 0;

    win[next_idx] = (uint16_t)adc_read();
    next_idx = (next_idx + 1u) % WINDOW;
    if (count < WINDOW) count++;

    uint32_t sum = 0;
    for (unsigned i = 0; i < count; i++) sum += win[i];
    *value = (int16_t)((int32_t)(sum / count) + settings_get(SET_OFFSET));
    return 1;
}
