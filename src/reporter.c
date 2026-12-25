#include <stdint.h>
#include "arq.h"
#include "board.h"
#include "bytepack.h"
#include "crc16.h"
#include "fifo.h"
#include "frame.h"
#include "reporter.h"

#define QCAP          8u
#define FRAME_MAGIC   0xA5u
#define ATTEMPTS      4u

typedef struct { uint8_t seq; int16_t value; } report_t;

static report_t qmem[QCAP];
static arq_t snd;
static uint8_t next_seq;

static int ack_src(void *ctx)
{
    (void)ctx;
    return radio_acked();
}

/* Wait after transmission k before the next attempt (or abandon, after the last). */
static const uint16_t timeout_ms[ATTEMPTS] = { 200u, 400u, 800u, 1600u };

void reporter_init(void)
{
    arq_init(&snd, qmem, sizeof qmem[0], QCAP, timeout_ms, ATTEMPTS);
    next_seq = 0;
}

void reporter_push(int16_t value)
{
    report_t r;
    r.seq = next_seq++;                           /* dropped reports consume a sequence number too */
    r.value = value;
    (void)arq_push(&snd, &r, FIFO_REJECT_NEW);    /* a full queue refuses the new report; arq counts it */
}

void reporter_step(uint32_t now)
{
    uint8_t p[3];
    uint8_t f[7];
    const report_t *r;
    size_t n;

    if (arq_step(&snd, now, ack_src, NULL)) {
        r = arq_front(&snd);
        p[0] = r->seq;
        bytes_put_le(&p[1], (uint16_t)r->value, 2);            /* value, little endian */
        n = frame_build(f, sizeof f, FRAME_MAGIC, p, sizeof p, &CRC16_CCITT_FALSE);
        radio_send(f, n);
    }
}

unsigned reporter_queued(void) { return arq_count(&snd); }

uint32_t reporter_dropped(void) { return arq_dropped(&snd); }
