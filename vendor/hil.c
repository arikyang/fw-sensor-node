/* 實機版的 board.h。晶片沒有 EEPROM，設定放在重置後保留的 RAM；時間、ADC 與無線由測試控制。 */
#include <string.h>
#include "board.h"
#include "hil.h"
extern int sim_link_up, sim_adc;
extern uint32_t sim_now;
static int ack;
int uart_getc(void) { return hil_rx1(); }
void uart_puts(const char *s) { hil_tx(s, strlen(s)); }
uint32_t millis(void) { return sim_now; }
int adc_read(void) { return sim_adc; }
void radio_send(const uint8_t *b, size_t n) { hil_frame(b, n); if (sim_link_up) ack = 1; }
void sim_late_ack(void) { ack = 1; }
int sim_ack_line(void) { return ack; }
int radio_acked(void) { int a = ack; ack = 0; return a; }
void nvm_read(uint32_t o, void *b, size_t n) { if (o + n <= NVM_SIZE) memcpy(b, hil_keep.nv + o, n); }
void nvm_write(uint32_t o, const void *b, size_t n) { const uint8_t *p = b; if (o + n > NVM_SIZE) return; while (n--) { hil_op(); hil_keep.nv[o++] = *p++; } }
