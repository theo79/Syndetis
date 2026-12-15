// Portable rotary encoder logic, compiled with a host C compiler.
// This does not test the GPIO interrupt handler or a physical encoder.
#include "encoder_logic.h"
#include "board.h"
#include <stdio.h>
#include <stdlib.h>

#define CHECK(x) do { if (!(x)) { fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #x); exit(1); } } while (0)

#define U(pressed,detents,now) encoder_logic_update(&s,pressed,detents,now)
static int turn(encoder_t *e, const uint8_t *ab, int count)
{
    int steps = 0;
    for (int i = 0; i < count; ++i) steps += encoder_decode(e, ab[i]);
    return steps;
}

static void encoder_tests(void)
{
    // Quadrature: ab = leading<<1 | trailing, idle 3. Clockwise drops the leading channel first.
    encoder_t e = {.ab = 3};
    const uint8_t cw[] = {1,0,2,3}, ccw[] = {2,0,1,3};
    CHECK(turn(&e,cw,4)==1); CHECK(turn(&e,ccw,4)==-1);
    CHECK(turn(&e,cw,4)+turn(&e,cw,4)==2);
    const uint8_t bounce[] = {1,3,1,3,1,0,1,0,2,0,2,3,2,3};
    CHECK(turn(&e,bounce,14)==1);
    const uint8_t half_back[] = {1,0,1,3}, glitch[] = {3,3,3};
    CHECK(turn(&e,half_back,4)==0); CHECK(turn(&e,glitch,3)==0);
    const uint8_t missed_edge[] = {1,0,3}; // One lost interrupt still gives the detent.
    CHECK(turn(&e,missed_edge,3)==1);

    encoder_logic_t s;
    encoder_logic_reset(&s,false);
    CHECK(!U(0,3,0)); CHECK(!U(0,0,30)); // Rotation before arming is discarded.
    CHECK(!U(0,0,35));
    CHECK(!U(1,0,40)); CHECK(!U(1,0,70));
    CHECK(!U(1,0,569));
    CHECK(U(1,0,570)==BUTTON_BACK);
    CHECK(!U(1,0,2000));
    CHECK(!U(0,0,2010)); CHECK(!U(0,0,2040)); // Suppress short.
    CHECK(!U(1,0,2100)); CHECK(!U(1,0,2130));
    CHECK(!U(1,2,2150)); // Turning while pressed is ignored.
    CHECK(!U(0,0,2200)); CHECK(U(0,0,2230)==BUTTON_OK);
    CHECK(!U(0,0,2300));
    // Menus: clockwise is DOWN, one event per detent, queued one per poll.
    CHECK(U(0,1,2400)==BUTTON_DOWN); CHECK(!U(0,0,2410));
    CHECK(U(0,-1,2500)==BUTTON_UP); CHECK(!U(0,0,2510));
    CHECK(U(0,3,2600)==BUTTON_DOWN); CHECK(U(0,0,2610)==BUTTON_DOWN);
    CHECK(U(0,0,2620)==BUTTON_DOWN); CHECK(!U(0,0,2630));
    CHECK(U(0,2,2700)==BUTTON_DOWN); CHECK(U(0,-1,2710)==BUTTON_UP); // Reversal drops the queue.
    CHECK(!U(0,0,2720));
    CHECK(U(0,1,2730)==BUTTON_DOWN); CHECK(U(0,1,2740)==BUTTON_DOWN); // Fast, but no repeats in menus.
    CHECK(!U(0,0,2750));
    // Editors: clockwise is UP; a fast same-direction detent adds repeat steps.
    s.editing=true;
    CHECK(U(0,1,3000)==BUTTON_UP); CHECK(!U(0,0,3010));
    CHECK(U(0,1,3200)==BUTTON_UP); CHECK(!U(0,0,3210)); // Slow turn: single steps.
    CHECK(U(0,1,3240)==BUTTON_UP);
    for (int i = 1; i < ENCODER_FAST_STEPS; ++i) CHECK(U(0,0,3240+10*i)==BUTTON_UP_REPEAT);
    CHECK(!U(0,0,3300));
    CHECK(U(0,-1,3310)==BUTTON_DOWN); CHECK(!U(0,0,3320)); // Reversal is never boosted.
    CHECK(U(0,-1,3330)==BUTTON_DOWN); CHECK(U(0,0,3340)==BUTTON_DOWN_REPEAT);
    s.editing=false; CHECK(!U(0,0,3350)); // Leaving the editor drops queued repeats.
    // A press takes the poll; the queued detent follows on the next one.
    CHECK(!U(1,0,4000)); CHECK(!U(1,0,4030)); CHECK(!U(0,0,4040));
    encoder_logic_reset(&s,true); // Held through splash cannot navigate.
    CHECK(!U(1,0,0)); CHECK(!U(1,0,1000));
    CHECK(!U(0,0,1010)); CHECK(!U(0,0,1040));
    CHECK(!U(1,0,1050)); CHECK(!U(1,0,1080));
    CHECK(!U(0,0,1100)); CHECK(!U(1,0,1110)); // Release bounce.
    CHECK(!U(0,0,1120)); CHECK(U(0,0,1150)==BUTTON_OK);
}

int main(void)
{
    encoder_tests();
    printf("PASS: encoder decode/bounce/glitch, detent queue, reversal, editor acceleration, OK debounce/hold\n");
    return 0;
}
