// blink of three leds by hand, millis()
static unsigned long t[3]; static bool on[3];
static const int per[3]={1000,500,250};
void setup(){ for(int i=0;i<3;i++){pinMode(11+i,OUTPUT);digitalWrite(11+i,on[i]=1);} }
void loop(){ unsigned long now=millis(); for(int i=0;i<3;i++) if(now-t[i]>=per[i]){t[i]+=per[i];digitalWrite(11+i,on[i]=!on[i]);} }
