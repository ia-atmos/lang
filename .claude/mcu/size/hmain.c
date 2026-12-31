#include "atmos.h"
double atm_next(void); void rep(const char*);
void digitalWrite(unsigned char p, unsigned char v){}
int main(void){ rep("start"); atm_init(0,0); rep("init"); AStatus st=atm_main(); rep("main");
 for(int i=0;i<1000&&st==A_OK;i++){ st=atm_emit(a_int((AInt)atm_next())); if(i==0||i==999) rep("emit"); } return st; }
