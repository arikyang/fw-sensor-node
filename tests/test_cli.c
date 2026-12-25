#include <stdio.h>
#include <string.h>
#include "simcore.h"

#include "check.h"
#define EXPECT_STR(actual, want) CHECK_AS(strcmp((actual), (want)) == 0, "L%d %s == %s", __LINE__, #actual, #want)

static void mkline(char *s, size_t n)
{
    memset(s, 'x', n);
    memcpy(s, "get ", 4);
    s[n] = '\0';
}

static int t_commands(void)
{
    EXPECT_STR(sim_cmd("get interval"), "interval=1000\n");
    EXPECT_STR(sim_cmd("get offset"), "offset=0\n");
    EXPECT_STR(sim_cmd("get alarm"), "alarm=3000\n");
    EXPECT_STR(sim_cmd("get Interval"), "ERR name\n");
    EXPECT_STR(sim_cmd("get"), "ERR args\n");
    EXPECT_STR(sim_cmd("get interval alarm"), "ERR args\n");
    EXPECT_STR(sim_cmd("frob"), "ERR unknown\n");
    EXPECT_STR(sim_cmd("STAT"), "ERR unknown\n");
    EXPECT_STR(sim_cmd("stat extra"), "ERR args\n");
    EXPECT_STR(sim_cmd("stat"), "queued=0 dropped=0\n");
    EXPECT_STR(sim_cmd(""), "");
    EXPECT_STR(sim_cmd("   \t  "), "");
    EXPECT_STR(sim_cmd("   get \t  interval   "), "interval=1000\n");

    EXPECT_STR(sim_cmd("set interval 500"), "OK\n");
    EXPECT_STR(sim_cmd("get interval"), "interval=500\n");
    EXPECT_STR(sim_cmd("set interval 0x10"), "ERR value\n");
    EXPECT_STR(sim_cmd("set interval 12abc"), "ERR value\n");
    EXPECT_STR(sim_cmd("set interval +"), "ERR value\n");
    EXPECT_STR(sim_cmd("set interval"), "ERR args\n");
    EXPECT_STR(sim_cmd("set interval 1 2"), "ERR args\n");
    EXPECT_STR(sim_cmd("set bogus 1"), "ERR name\n");
    EXPECT_STR(sim_cmd("set interval 99"), "ERR value\n");
    EXPECT_STR(sim_cmd("set interval 60001"), "ERR value\n");
    EXPECT_STR(sim_cmd("set interval -1"), "ERR value\n");
    EXPECT_STR(sim_cmd("set interval 1234567890123"), "ERR value\n");
    EXPECT_STR(sim_cmd("get interval"), "interval=500\n");
    EXPECT_STR(sim_cmd("set interval +100"), "OK\n");
    EXPECT_STR(sim_cmd("set interval 60000"), "OK\n");
    EXPECT_STR(sim_cmd("get interval"), "interval=60000\n");

    EXPECT_STR(sim_cmd("set offset -500"), "OK\n");
    EXPECT_STR(sim_cmd("set offset -501"), "ERR value\n");
    EXPECT_STR(sim_cmd("set offset +500"), "OK\n");
    EXPECT_STR(sim_cmd("set offset 501"), "ERR value\n");
    EXPECT_STR(sim_cmd("get offset"), "offset=500\n");

    EXPECT_STR(sim_cmd("set alarm 4095"), "OK\n");
    EXPECT_STR(sim_cmd("set alarm 4096"), "ERR value\n");
    EXPECT_STR(sim_cmd("set alarm -0"), "OK\n");
    EXPECT_STR(sim_cmd("get alarm"), "alarm=0\n");
    EXPECT_STR(sim_cmd("set alarm -"), "ERR value\n");
    return 0;
}

static int t_editing(void)
{
    char a[80], b[80], c[260], p[64];

    /* backspace and DEL */
    EXPECT_STR(sim_cmd("gex\x08t interval"), "interval=1000\n");
    EXPECT_STR(sim_cmd("\x08"), "");
    EXPECT_STR(sim_cmd("\x08\x7F" "get offset"), "offset=0\n");
    EXPECT_STR(sim_cmd("get intervalx\x08"), "interval=1000\n");

    /* CR, CRLF */
    sim_out();
    sim_type("get alarm\r");
    sim_run(2);
    EXPECT_STR(sim_out(), "alarm=3000\n");
    sim_type("get alarm\r\n");
    sim_run(2);
    EXPECT_STR(sim_out(), "alarm=3000\n");

    /* 63 characters is allowed, 64 is not */
    mkline(a, 63);
    EXPECT_STR(sim_cmd(a), "ERR name\n");
    mkline(b, 64);
    EXPECT_STR(sim_cmd(b), "ERR toolong\n");
    mkline(c, 259);
    EXPECT_STR(sim_cmd(c), "ERR toolong\n");
    sim_out();
    sim_type(b);
    sim_type("\r\n");
    sim_run(2);
    EXPECT_STR(sim_out(), "ERR toolong\n");
    EXPECT_STR(sim_cmd("get alarm"), "alarm=3000\n");

    /* 63 characters with trailing spaces is a valid command */
    memset(p, ' ', sizeof p);
    memcpy(p, "get interval", 12);
    p[63] = '\0';
    EXPECT_STR(sim_cmd(p), "interval=1000\n");
    return 0;
}

int main(void)
{
    int rc;
    sim_factory();
    if ((rc = sim_boot(t_commands)) != 0) return rc;
    sim_factory();
    if ((rc = sim_boot(t_editing)) != 0) return rc;
    return 0;
}
