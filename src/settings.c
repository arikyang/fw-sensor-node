#include <stddef.h>
#include <stdint.h>
#include "board.h"
#include "crc16.h"
#include "nvmcfg.h"
#include "settings.h"

static const nvmcfg_item_t items[SET_COUNT] = {
    { "interval", 100,  60000, 1000 },
    { "offset",   -500, 500,   0    },
    { "alarm",    0,    4095,  3000 },
};

static int64_t values[SET_COUNT];

static void nvm_rd(void *ctx, uint32_t off, void *buf, size_t len)
{
    (void)ctx;
    nvm_read(off, buf, len);
}

static void nvm_wr(void *ctx, uint32_t off, const void *buf, size_t len)
{
    (void)ctx;
    nvm_write(off, buf, len);
}

/* Two slots 16 bytes apart. A value outside its range is rejected, both on load and on set. */
static nvmcfg_t cfg = {
    .items = items,
    .count = SET_COUNT,
    .val = values,
    .io = { .read = nvm_rd, .write = nvm_wr, .ctx = NULL },
    .base = 0u,
    .stride = 16u,
    .magic = 0xA5u,
    .width = 2u,
    .seq_bytes = 4u,
    .crc = &CRC16_CCITT_FALSE,
    .policy = NVMCFG_REJECT,
};

void settings_init(void)
{
    (void)nvmcfg_init(&cfg);
}

int settings_index(const char *name, size_t len)
{
    return nvmcfg_find(&cfg, name, len);
}

const char *settings_name(int idx)
{
    return nvmcfg_name(&cfg, (unsigned)idx);
}

int32_t settings_get(int idx)
{
    return (int32_t)nvmcfg_get(&cfg, (unsigned)idx);
}

int settings_set(int idx, int32_t value)
{
    if (idx < 0) return -1;
    return nvmcfg_set(&cfg, (unsigned)idx, value);
}
