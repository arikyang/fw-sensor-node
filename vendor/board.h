/* Sensor node board support. */
#ifndef BOARD_H
#define BOARD_H
#include <stddef.h>
#include <stdint.h>
int      uart_getc(void);                                   /* next received character, -1 if none */
void     uart_puts(const char *s);
uint32_t millis(void);                                      /* free running, wraps at 2^32 */
int      adc_read(void);                                    /* 0..4095 */
void     radio_send(const uint8_t *buf, size_t len);
int      radio_acked(void);                                 /* 1 once after an ACK arrived, then 0 */
#define  NVM_SIZE 512                                       /* erased state is 0xFF */
void     nvm_read(uint32_t off, void *buf, size_t len);
void     nvm_write(uint32_t off, const void *buf, size_t len);  /* byte by byte; power loss can stop it anywhere */
#endif
