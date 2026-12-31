// runs an ELF on a simulated ATmega328P: trace of PB3..PB5 (pins 11-13), awake cycles, deepest SP
#include <stdio.h>
#include <stdlib.h>
#include <simavr/sim_avr.h>
#include <simavr/sim_elf.h>
#include <simavr/avr_ioport.h>
static void nosleep(avr_t* a, avr_cycle_count_t n){}
static avr_t* avr; static long ev; static int quiet;
static void pin(struct avr_irq_t* i, uint32_t v, void* p){ ev++; if(!quiet) printf("%8.1f ms  D%ld=%u\n", avr->cycle/16000.0, 8+(long)p, v&1); }
int main(int c,char**v){ elf_firmware_t f={0}; if(elf_read_firmware(v[1],&f))return 1; double secs=atof(v[2]); quiet=c>3;
 avr=avr_make_mcu_by_name("atmega328p"); avr_init(avr); f.frequency=16000000; avr_load_firmware(avr,&f);
 for(long b=3;b<=5;b++) avr_irq_register_notify(avr_io_getirq(avr,AVR_IOCTL_IOPORT_GETIRQ('B'),b),pin,(void*)b);
 unsigned long long end=secs*16e6, awake=0; unsigned minsp=0xffff; avr->sleep=nosleep;
 // sleep: simavr skips cycles through avr->sleep callback; count cycles while running
 while(avr->cycle<end){ unsigned long long a=avr->cycle; int run=avr->state==cpu_Running; int s=avr_run(avr); if(run && avr->state!=cpu_Sleeping) awake+=avr->cycle-a; else if(run) awake+=1; unsigned sp=avr->data[0x5d]|(avr->data[0x5e]<<8); if(sp && sp<minsp && avr->cycle>50) minsp=sp; if(s==cpu_Done||s==cpu_Crashed){printf("stop %d\n",s);break;} }
 printf("events=%ld awake=%.4f%% of %.1f s, deepest stack=%u B\n",ev,100.0*awake/avr->cycle,avr->cycle/16e6,0x8ff-minsp); }
