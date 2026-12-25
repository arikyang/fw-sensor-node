#include <stdio.h>
#include <string.h>
#include "simcore.h"

#include "check.h"

static int16_t frame_value(const struct sim_frame *f)
{
    return (int16_t)(f->d[3] | (f->d[4] << 8));
}

static int t_default_timing(void)
{
    uint32_t base = sim_start;
    sim_run(999);
    CHECK(sim_nframes == 0);
    sim_run(1);
    CHECK(sim_nframes == 1 && sim_frames[0].t == base + 1000u);
    sim_run(2000);
    CHECK(sim_nframes == 3);
    CHECK(sim_frames[1].t == base + 2000u && sim_frames[2].t == base + 3000u);
    return 0;
}

static int t_interval_change(void)
{
    sim_run(500);
    uint32_t t0 = sim_now;
    CHECK(strcmp(sim_cmd("set interval 300"), "OK\n") == 0);   /* restart at t0+1 */
    int before = sim_nframes;
    sim_run(298);
    CHECK(sim_nframes == before);
    sim_run(1);
    CHECK(sim_nframes == before + 1 && sim_frames[before].t == t0 + 301u);
    return 0;
}

static int t_average(void)
{
    CHECK(strcmp(sim_cmd("set interval 100"), "OK\n") == 0);
    uint32_t r = sim_now - 1u;                 /* restart time of the interval change */
    for (int k = 1; k <= 10; k++) {
        sim_adc = 100 * k;
        sim_run((r + 100u * (uint32_t)k) - sim_now);
    }
    CHECK(sim_nframes == 10);
    for (int k = 1; k <= 10; k++) {
        int lo = k > 8 ? k - 7 : 1;
        int cnt = k - lo + 1;
        int sum = 0;
        for (int j = lo; j <= k; j++) sum += 100 * j;
        CHECK(frame_value(&sim_frames[k - 1]) == sum / cnt);
    }
    return 0;
}

static int t_offset(void)
{
    CHECK(strcmp(sim_cmd("set offset -500"), "OK\n") == 0);
    sim_run(1000);                             /* adc is 1000 */
    CHECK(sim_nframes == 1);
    CHECK(frame_value(&sim_frames[0]) == 500);
    return 0;
}

static int t_wrap(void)
{
    uint32_t base = sim_start;
    sim_run(6000);                             /* millis() wraps during this run */
    CHECK(sim_nframes == 6);
    for (int k = 0; k < 6; k++) {
        CHECK(sim_frames[k].t == (uint32_t)(base + 1000u * (uint32_t)(k + 1)));
    }
    return 0;
}

int main(void)
{
    int rc;
    sim_factory();
    if ((rc = sim_boot(t_default_timing))) return rc;
    sim_factory();
    if ((rc = sim_boot(t_interval_change))) return rc;
    sim_factory();
    if ((rc = sim_boot(t_average))) return rc;
    sim_factory();
    if ((rc = sim_boot(t_offset))) return rc;
    sim_factory();
    sim_start = 0xFFFFF000u;
    rc = sim_boot(t_wrap);
    sim_start = 0;
    return rc;
}
