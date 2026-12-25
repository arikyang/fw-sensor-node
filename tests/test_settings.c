#include <stdio.h>
#include <string.h>
#include "simcore.h"
#include "check.h"

static int want[3];                 /* interval, offset, alarm expected after reboot */
static const char *set_line;

static int t_defaults_or_check(void)
{
    char e[32];
    snprintf(e, sizeof e, "interval=%d\n", want[0]);
    if (strcmp(sim_cmd("get interval"), e) != 0) return 1;
    snprintf(e, sizeof e, "offset=%d\n", want[1]);
    if (strcmp(sim_cmd("get offset"), e) != 0) return 2;
    snprintf(e, sizeof e, "alarm=%d\n", want[2]);
    if (strcmp(sim_cmd("get alarm"), e) != 0) return 3;
    return 0;
}

static int t_set(void)
{
    return strcmp(sim_cmd(set_line), "OK\n") == 0 ? 0 : 1;
}

static int reads(int iv, int of, int al)
{
    want[0] = iv;
    want[1] = of;
    want[2] = al;
    return sim_boot(t_defaults_or_check);
}

static int run_set(const char *line)
{
    set_line = line;
    return sim_boot(t_set);
}

int main(void)
{
    static char buf[32];

    sim_factory();
    CHECK(reads(1000, 0, 3000) == 0);          /* never stored: defaults */

    CHECK(run_set("set interval 200") == 0);
    CHECK(run_set("set offset -7") == 0);
    CHECK(run_set("set alarm 1234") == 0);
    CHECK(reads(200, -7, 1234) == 0);          /* survives power-up */

    /* repeated saves across reboots keep every field */
    for (int i = 0; i < 12; i++) {
        snprintf(buf, sizeof buf, "set interval %d", 100 + i * 37);
        CHECK(run_set(buf) == 0);
        CHECK(reads(100 + i * 37, -7, 1234) == 0);
    }

    sim_factory();
    CHECK(reads(1000, 0, 3000) == 0);          /* erased NVM: defaults again */
    return 0;
}
