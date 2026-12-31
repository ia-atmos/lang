#include "atmos.h"
#include <stdint.h>
#include <string.h>
double atm_next(void); void* _sbrk(int);
extern uint32_t etext,sdata,edata,sbss,ebss,stack_top; int main(void);
static int sh(int op, const void* a){ register int r0 __asm__("r0")=op; register const void* r1 __asm__("r1")=a; __asm__ volatile("bkpt 0xAB":"+r"(r0):"r"(r1):"memory"); return r0; }
static void puts0(const char* s){ sh(4,s); }
static void num(long n){ char b[12]; int i=11; b[i]=0; if(!n) b[--i]='0'; while(n){ b[--i]='0'+n%10; n/=10; } puts0(b+i); }
static char* brk=0; static char* lim;
void* _sbrk(int n){ if(!brk) brk=(char*)&ebss; char* o=brk; char* sp=(char*)&n; if(o+n>sp-64){ puts0("OUT OF MEMORY\n"); sh(0x18,(void*)0x20026);} brk+=n; if(brk>lim) lim=brk; return o; }
void Hard(void){ puts0("HARDFAULT\n"); sh(0x18,(void*)0x20026); for(;;); }
static long now;
void digitalWrite(unsigned char p, unsigned char v){ num(now); puts0(" D"); num(p); puts0(v?"=1\n":"=0\n"); }
void Reset(void){ memcpy(&sdata,&etext,(char*)&edata-(char*)&sdata); for(uint32_t*p=&sbss;p<&ebss;p++)*p=0; 
  for(uint32_t* p=&ebss;(char*)p<(char*)__builtin_frame_address(0)-64;p++)*p=0xA5A5A5A5; main(); sh(0x18,(void*)0x20026); for(;;); }
__attribute__((section(".vec"),used)) const void* vec[16]={&stack_top,Reset,Hard,Hard};
int main(void){ atm_init(0,0); AStatus st=atm_main(); while(st==A_OK && now<2000){ double n=atm_next(); now+=(long)n; st=atm_emit(a_int((AInt)n)); }
 uint32_t* p=(uint32_t*)(((uintptr_t)lim+3)&~3u); while(*p==0xA5A5A5A5) p++;
 puts0("static="); num((char*)&ebss-(char*)&sdata); puts0(" heap="); num(lim-(char*)&ebss); puts0(" cstack="); num((char*)&stack_top-(char*)p); puts0("\n"); return st; }
