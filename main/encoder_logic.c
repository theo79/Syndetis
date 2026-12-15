#include "encoder_logic.h"
#include "board.h"
#include <string.h>

int encoder_decode(encoder_t *e, uint8_t ab)
{
    // Indexed by (previous << 2) | current. Clockwise runs 3 -> 1 -> 0 -> 2 -> 3.
    // Contact bounce steps back and forth and cancels; a glitch that has gone by
    // the time the pins are read is "no change" and scores 0.
    static const int8_t quarter[16] = {0, -1, 1, 0, 1, 0, 0, -1, -1, 0, 0, 1, 0, 1, -1, 0};
    e->quarters += quarter[((e->ab & 3) << 2) | (ab & 3)];
    e->ab = ab & 3;
    if (e->ab != 3) return 0;
    int step = e->quarters >= 2 ? 1 : e->quarters <= -2 ? -1 : 0;
    e->quarters = 0;
    return step;
}

void encoder_logic_reset(encoder_logic_t *s, bool pressed)
{
    memset(s, 0, sizeof(*s));
    s->released_since = s->changed = -1;
    s->raw = s->stable = pressed;
}

uint8_t encoder_logic_update(encoder_logic_t *s, bool pressed, int detents, int64_t now)
{
    uint8_t events = 0;
    if (pressed != s->raw || s->changed < 0) { s->raw = pressed; s->changed = now; }
    if (now - s->changed >= BUTTON_DEBOUNCE_MS && s->stable != pressed) {
        s->stable = pressed;
        if (s->armed) {
            if (pressed) {
                s->ok_since = now; s->ok_active = true; s->long_sent = false;
            } else if (s->ok_active) {
                if (!s->long_sent) events |= now - s->ok_since >= BUTTON_HOLD_MS ? BUTTON_BACK : BUTTON_OK;
                s->ok_active = false;
            }
        }
    }
    if (!s->armed) {
        if (pressed) s->released_since = -1;
        else if (s->released_since < 0) s->released_since = now;
        else if (now - s->released_since >= BUTTON_DEBOUNCE_MS) s->armed = true;
        return 0;
    }
    if (s->ok_active && s->stable && !s->long_sent && now - s->ok_since >= BUTTON_HOLD_MS) {
        s->long_sent = true;
        events |= BUTTON_BACK;
    }
    // Turning while the switch is down is ignored, so a press cannot move the selection.
    if (s->ok_active) { s->pending = s->boost = 0; return events; }
    if (detents) {
        int direction = detents > 0 ? 1 : -1;
        if (direction != s->last_direction) s->pending = s->boost = 0;
        s->pending += detents;
        if (s->editing && direction == s->last_direction && now - s->last_step <= ENCODER_FAST_MS)
            s->boost += detents * (ENCODER_FAST_STEPS - 1);
        s->last_direction = direction; s->last_step = now;
    }
    if (!s->editing) s->boost = 0;
    if (!events && (s->pending || s->boost)) {
        int *queue = s->pending ? &s->pending : &s->boost;
        bool clockwise = *queue > 0;
        *queue -= clockwise ? 1 : -1;
        // Menus: clockwise moves down the list. Editors: clockwise increases the value.
        bool up = (clockwise == s->editing) != (ENCODER_REVERSE != 0);
        if (queue == &s->pending) events = up ? BUTTON_UP : BUTTON_DOWN;
        else events = up ? BUTTON_UP_REPEAT : BUTTON_DOWN_REPEAT;
    }
    return events;
}
