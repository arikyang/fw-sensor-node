#ifndef CLI_H
#define CLI_H
#include <stdint.h>

void cli_init(void);
void cli_step(uint32_t now);   /* consumes all received characters */

#endif
