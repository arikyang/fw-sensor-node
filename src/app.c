#include "app.h"
#include "board.h"
#include "cli.h"
#include "reporter.h"
#include "sampler.h"
#include "settings.h"

void app_init(void)
{
    settings_init();
    sampler_init(millis());
    reporter_init();
    cli_init();
}

void app_step(void)
{
    uint32_t now = millis();
    int16_t value;

    cli_step(now);
    if (sampler_step(now, &value)) reporter_push(value);
    reporter_step(now);
}
