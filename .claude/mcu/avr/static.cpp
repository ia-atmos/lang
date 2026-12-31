// By hand: what a compiler could emit for the blink of three trails with a
// static layout: one state (pc) and one timer per trail, no heap.
#include <avr/sleep.h>
typedef int32_t s32;
struct Trail { uint8_t pc; s32 ms; };
static Trail trl[3];
static void out (uint8_t led, bool v) { digitalWrite(led, v); }
#define AWAIT(n,t) tr->pc=n; tr->ms+=t; return; case n:;
static void T1 (Trail* tr) { switch (tr->pc) { case 0: for (;;) { out(11,1); AWAIT(1,1000) out(11,0); AWAIT(2,1000) } } }
static void T2 (Trail* tr) { switch (tr->pc) { case 0: for (;;) { out(12,1); AWAIT(1,500)  out(12,0); AWAIT(2,500)  } } }
static void T3 (Trail* tr) { switch (tr->pc) { case 0: for (;;) { out(13,1); AWAIT(1,250)  out(13,0); AWAIT(2,250)  } } }
static void (*const run[3])(Trail*) = { T1, T2, T3 };
static s32 next () { s32 m = trl[0].ms; for (uint8_t i=1;i<3;i++) if (trl[i].ms<m) m=trl[i].ms; return m; }
// one emit of time: every trail that expires runs, in lexical order, at its own instant
static void emit (s32 dt) {
    while (dt > 0) { s32 d = next(); if (d > dt) d = dt; dt -= d;
        for (uint8_t i=0;i<3;i++) trl[i].ms -= d;
        for (uint8_t i=0;i<3;i++) if (trl[i].ms <= 0) run[i](&trl[i]); }
}
EMPTY_INTERRUPT(TIMER1_COMPA_vect);
void setup () {
    TIMSK0 = 0; TCCR1A = 0; TCCR1B = 0b101; TIMSK1 = 1<<OCIE1A;     // 15.625 ticks per ms
    for (uint8_t p=11;p<=13;p++) pinMode(p, OUTPUT);
    for (uint8_t i=0;i<3;i++) run[i](&trl[i]);
    uint16_t old = 0; uint8_t rem = 0;                              // 8ths of a tick not yet used
    for (;;) {
        s32 d = next(); if (d > 4000) d = 4000;
        uint32_t t8 = (uint32_t)d*125 + rem; uint16_t inc = t8>>3; rem = t8&7;
        old += inc; OCR1A = old; TIFR1 = 1<<OCF1A;
        set_sleep_mode(SLEEP_MODE_IDLE); cli(); while (!(TIFR1&(1<<OCF1A)) && (int16_t)(TCNT1-old)<0) { sleep_enable(); sei(); sleep_cpu(); sleep_disable(); cli(); } sei();
        emit(d);
    }
}
void loop () {}
