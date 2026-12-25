#ifndef SETTINGS_H
#define SETTINGS_H
#include <stddef.h>
#include <stdint.h>

enum { SET_INTERVAL, SET_OFFSET, SET_ALARM, SET_COUNT };

void        settings_init(void);                            /* load from NVM; defaults if never stored */
int         settings_index(const char *name, size_t len);   /* -1 if unknown (case sensitive) */
const char *settings_name(int idx);
int32_t     settings_get(int idx);
/* Range-checks, applies and stores atomically. Returns -1 and changes nothing if out of range. */
int         settings_set(int idx, int32_t value);

#endif
