#ifndef PLATFORM_H
#define PLATFORM_H
#include <stdint.h>
#include "ttg_ui.h"
void board_init(void);
void board_os_start(void);
unsigned board_key_event(void);
unsigned board_key(void);
unsigned board_skill(void);
void board_frame(const TTG_Frame *f);
void board_alarm(unsigned on,unsigned risk);
int uart_get(void);
void uart_write(const char *s);
void pin_mode(unsigned pin,unsigned mode);
void pin_write(unsigned pin,unsigned high);
unsigned pin_read(unsigned pin);
void delay_us(unsigned us);
void displays_init(void);
void displays_frame(const TTG_Frame *f);
extern volatile uint32_t uart_rx_drops;
#endif
