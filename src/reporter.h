#ifndef REPORTER_H
#define REPORTER_H
#include <stdint.h>

void     reporter_init(void);
void     reporter_push(int16_t value);     /* new report; dropped (and counted) if the queue is full */
void     reporter_step(uint32_t now);      /* transmit / ACK / retry state machine */
unsigned reporter_queued(void);
uint32_t reporter_dropped(void);

#endif
