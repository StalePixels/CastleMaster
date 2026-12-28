#ifndef NEXT_H
#define NEXT_H
#include <stdint.h>
extern uint8_t nm[65536];
uint16_t next_sym(const char *name);
void next_load(const char *nex, const char *map, int bank);
unsigned long next_call(uint16_t at, const uint8_t *args, int n);   /* T-states */
#endif
