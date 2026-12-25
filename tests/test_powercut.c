#include <stdio.h>
#include <string.h>
#include "simcore.h"
#include "check.h"

/* Expected full settings for the observe child: A = old state, B = new state. */
static int cand_a[3], cand_b[3];
static const char *set_line;

static int t_set_line(void)
{
    return strcmp(sim_cmd(set_line), "OK\n") == 0 ? 0 : 1;
}

/* Returns 0 if all settings equal A, 2 if all equal B, 1 otherwise. */
static int t_observe(void)
{
    static const char *cmds[3] = { "get interval", "get offset", "get alarm" };
    int obs[3];
    int a = 1, b = 1;
    for (int i = 0; i < 3; i++) {
        if (sscanf(sim_cmd(cmds[i]), "%*[^=]=%d", &obs[i]) != 1) return 1;
    }
    for (int i = 0; i < 3; i++) {
        if (obs[i] != cand_a[i]) a = 0;
        if (obs[i] != cand_b[i]) b = 0;
    }
    if (a) return 0;
    if (b) return 2;
    return 1;
}

static int run_set(const char *line)
{
    set_line = line;
    return sim_boot(t_set_line);
}

/* Cuts power at byte n of one set. The state after power-up must be all-old or all-new. Returns 1 if new. */
static int cut_one(const char *what, const char *line, int old_iv, int of, int al, int new_iv, int n)
{
    cand_a[0] = old_iv; cand_a[1] = of; cand_a[2] = al;
    cand_b[0] = new_iv; cand_b[1] = of; cand_b[2] = al;
    sim_powercut_at(n);
    int rc = run_set(line);
    int obs = sim_boot(t_observe);
    CHECK_AS(rc == 0 || rc == SIM_POWERCUT, "%s %d: the set ran", what, new_iv);
    CHECK_AS(obs == 0 || obs == 2, "%s %d byte %d: old or new, never mixed", what, new_iv, n);
    CHECK_AS(rc != 0 || obs == 2, "%s %d byte %d: a completed set is kept", what, new_iv, n);
    return obs == 2;
}

int main(void)
{
    static char buf[32];
    int prev = 1000;

    for (int n = 1; n <= 16; n++) {               /* a previous value exists in the other slot */
        sim_factory();
        CHECK(!run_set("set interval 200") && !run_set("set offset -7") && !run_set("set alarm 1234"));
        cut_one("later set", "set interval 300", 200, -7, 1234, 300, n);
    }
    for (int n = 1; n <= 16; n++) {               /* first ever write, old state is the defaults */
        sim_factory();
        cut_one("first set", "set interval 300", 1000, 0, 3000, 300, n);
    }
    sim_factory();                                /* a long sequence of writes, cut at varying bytes */
    for (int k = 0; k < 60; k++) {
        int next = 1007 + 7 * k;
        snprintf(buf, sizeof buf, "set interval %d", next);
        if (cut_one("sequence", buf, prev, 0, 3000, next, k % 16 + 1)) prev = next;
    }
    return 0;
}
