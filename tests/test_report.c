#include <stdio.h>
#include <string.h>
#include "crc16.h"
#include "simcore.h"

#include "check.h"

static int frame_ok(const struct sim_frame *f)
{
    uint16_t crc = crc16_calc(&CRC16_CCITT_FALSE, &f->d[1], 4);
    return f->len == 7 && f->d[0] == 0xA5 && f->d[1] == 0x03 &&
           f->d[5] == (uint8_t)(crc >> 8) && f->d[6] == (uint8_t)(crc & 0xFF);
}

static int t_format(void)
{
    uint32_t base = sim_start;
    CHECK(strcmp(sim_cmd("set interval 100"), "OK\n") == 0);
    sim_run(100);                              /* first sample at base+101 */
    CHECK(sim_nframes == 1);
    CHECK(sim_frames[0].t == base + 101u);
    CHECK(frame_ok(&sim_frames[0]));
    CHECK(sim_frames[0].d[2] == 0);            /* seq */
    CHECK(sim_frames[0].d[3] == 0xE8 && sim_frames[0].d[4] == 0x03);   /* 1000, LE */
    CHECK(strcmp(sim_cmd("stat"), "queued=0 dropped=0\n") == 0);
    return 0;
}

static int t_seq_wrap(void)
{
    CHECK(strcmp(sim_cmd("set interval 100"), "OK\n") == 0);
    sim_run(30000);                            /* 300 reports, all acknowledged */
    CHECK(sim_nframes == 300);
    for (int k = 0; k < 300; k++) {
        CHECK(frame_ok(&sim_frames[k]));
        CHECK(sim_frames[k].d[2] == (uint8_t)k);
    }
    CHECK(strcmp(sim_cmd("stat"), "queued=0 dropped=0\n") == 0);
    return 0;
}

static int t_queue_full(void)
{
    sim_link_up = 0;                           /* no ACK ever */
    CHECK(strcmp(sim_cmd("set interval 100"), "OK\n") == 0);
    sim_run(1000);                             /* samples at +101..+1001: 10 reports */
    CHECK(strcmp(sim_cmd("stat"), "queued=8 dropped=2\n") == 0);
    return 0;
}

static int t_abandon(void)
{
    uint32_t base = sim_start;
    static const uint32_t when[5] = { 1000, 1200, 1600, 2400, 4000 };
    static const uint8_t seq[5] = { 0, 0, 0, 0, 1 };
    sim_link_up = 0;
    sim_run(4000);
    CHECK(sim_nframes == 5);
    for (int k = 0; k < 5; k++) {
        CHECK(sim_frames[k].t == base + when[k]);
        CHECK(sim_frames[k].d[2] == seq[k]);
    }
    CHECK(strcmp(sim_cmd("stat"), "queued=3 dropped=1\n") == 0);
    return 0;
}

static int t_retry_ack(void)
{
    uint32_t base = sim_start;
    sim_link_up = 0;
    sim_run(1100);                             /* report 0 sent at +1000, not acknowledged */
    CHECK(sim_nframes == 1);
    sim_link_up = 1;
    sim_run(100);                              /* retry at +1200 is acknowledged */
    CHECK(sim_nframes == 2);
    CHECK(sim_frames[1].t == base + 1200u && sim_frames[1].d[2] == 0);
    sim_run(1);                                /* ACK is consumed in the step after the send */
    CHECK(strcmp(sim_cmd("stat"), "queued=0 dropped=0\n") == 0);
    return 0;
}

int main(void)
{
    int rc;
    sim_factory();
    if ((rc = sim_boot(t_format))) return rc;
    sim_factory();
    if ((rc = sim_boot(t_seq_wrap))) return rc;
    sim_factory();
    if ((rc = sim_boot(t_queue_full))) return rc;
    sim_factory();
    if ((rc = sim_boot(t_abandon))) return rc;
    sim_factory();
    if ((rc = sim_boot(t_retry_ack))) return rc;
    return 0;
}
