#include <stdio.h>
#include <stdlib.h>
#include <malloc.h>
void* __real_malloc(size_t); void* __real_calloc(size_t,size_t); void* __real_realloc(void*,size_t); void __real_free(void*);
long live, peak, n, tot;
#define H 8
static void add(long d){ live+=d; if(live>peak) peak=live; }
void* __wrap_malloc(size_t s){ long* p=__real_malloc(s+H); p[0]=s; add(s); n++; tot++; return (char*)p+H; }
void* __wrap_calloc(size_t a,size_t b){ long* p=__real_calloc(1,a*b+H); p[0]=a*b; add(a*b); n++; tot++; return (char*)p+H; }
void* __wrap_realloc(void* q,size_t s){ if(!q) return __wrap_malloc(s); long* p=(long*)((char*)q-H); long o=p[0]; p=__real_realloc(p,s+H); p[0]=s; add(s-o); tot++; return (char*)p+H; }
void __wrap_free(void* q){ if(!q) return; long* p=(long*)((char*)q-H); add(-p[0]); n--; __real_free(p); }
static int k;
void rep(const char* s){ fprintf(stderr,"%-8s live=%ld blocks=%ld peak=%ld allocs=%ld\n",s,live,n,peak,tot); }
