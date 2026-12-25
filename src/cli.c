#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include "board.h"
#include "cli.h"
#include "cmdline.h"
#include "reporter.h"
#include "sampler.h"
#include "settings.h"

#define LINE_CHARS 63u

static char line[LINE_CHARS];
static cmdline_t cl;

static void reply(const char *s) { uart_puts(s); }

static void execute(const char *s, size_t n, uint32_t now)
{
    cmdline_tok_t tok[4];
    size_t total = cmdline_tokenize(s, n, tok, 4u);
    char buf[48];

    if (total == 0u) return;

    if (cmdline_is_word(&tok[0], "get")) {
        if (total != 2u) { reply("ERR args\n"); return; }
        int idx = settings_index(tok[1].p, tok[1].n);
        if (idx < 0) { reply("ERR name\n"); return; }
        snprintf(buf, sizeof buf, "%s=%ld\n", settings_name(idx), (long)settings_get(idx));
        reply(buf);
    } else if (cmdline_is_word(&tok[0], "set")) {
        if (total != 3u) { reply("ERR args\n"); return; }
        int idx = settings_index(tok[1].p, tok[1].n);
        if (idx < 0) { reply("ERR name\n"); return; }
        uint32_t mag;
        int neg;
        if (cmdline_parse_num(tok[2].p, tok[2].n, CMDLINE_NUM_SIGN, &mag, &neg) != 0 || mag > 0x7FFFFFFFu) {
            reply("ERR value\n");
            return;
        }
        int32_t value = neg ? -(int32_t)mag : (int32_t)mag;
        if (settings_set(idx, value) != 0) {
            reply("ERR value\n");
            return;
        }
        if (idx == SET_INTERVAL) sampler_restart(now);
        reply("OK\n");
    } else if (cmdline_is_word(&tok[0], "stat")) {
        if (total != 1u) { reply("ERR args\n"); return; }
        snprintf(buf, sizeof buf, "queued=%u dropped=%lu\n",
                 reporter_queued(), (unsigned long)reporter_dropped());
        reply(buf);
    } else {
        reply("ERR unknown\n");
    }
}

void cli_init(void)
{
    cmdline_init(&cl, line, sizeof line, CMDLINE_SKIP_NUL | CMDLINE_STICKY_OVERFLOW);
}

void cli_step(uint32_t now)
{
    int c;
    while ((c = uart_getc()) >= 0) {
        size_t n = 0;
        switch (cmdline_put(&cl, (uint8_t)c, &n)) {
        case CMDLINE_LINE:
            execute(line, n, now);
            break;
        case CMDLINE_TOOLONG:
            reply("ERR toolong\n");
            break;
        default:
            break;
        }
    }
}
