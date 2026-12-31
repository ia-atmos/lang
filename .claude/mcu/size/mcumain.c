#include "atmos.h"
#include <stdint.h>
double atm_next(void);
volatile uint32_t LED;
void digitalWrite(unsigned char p, unsigned char v){ if(v) LED|=1u<<p; else LED&=~(1u<<p); }
extern void board_sleep(double);
__attribute__((weak)) void board_sleep(double ms){ (void)ms; }
int main(void){
    atm_init(0, 0);
    AStatus st = atm_main();
    while (st==A_OK && atm_alive()) { double n = atm_next(); if (n<0) break; board_sleep(n); st = atm_emit(a_int((AInt)n)); }
    return st;
}
