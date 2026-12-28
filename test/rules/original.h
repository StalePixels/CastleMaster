#ifndef ORIGINAL_H
#define ORIGINAL_H
#include <stdint.h>
extern uint8_t om[65536], okeys[8];
extern unsigned long long otime;
extern int oborder;
void original_load(const char *disk);
int original_run(uint16_t from, uint16_t to, unsigned long long limit);
int original_call(uint16_t at, unsigned long long limit);
void original_set(uint16_t hl, uint16_t de, uint16_t ix, uint8_t a);
uint16_t original_pc(void);
long original_sound(int n, double *ms);
#define OW(a) ((int16_t)(om[a] | om[(a) + 1] << 8))
#endif
