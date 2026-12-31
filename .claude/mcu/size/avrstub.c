#include <stddef.h>
long clock(void){return 0;} void* fopen(const char*a,const char*b){return NULL;} int remove(const char*a){return -1;} void _Exit(int c){for(;;);} long _CLOCKS_PER_SEC_=1;
#include <stdlib.h>
unsigned long long strtoull(const char*s,char**e,int b){return strtoul(s,e,b);} float strtof(const char*s,char**e){return strtod(s,e);} char* strerror(int e){return "";}
