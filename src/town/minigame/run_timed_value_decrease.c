#include "common.h"
#include "shared/entity.h"
#include "town/person/effects.h"
#include "sdk/libc.h"
#include "town/minigame.h"
#include "town/minigame/keima.h"

/* At the race's gallop, moves the object -16 in Y for 24 updates with random bursts; once the stage drops below it,
 * adds 320 back. */
void run_timed_value_decrease(TimedValueDecreaseObject *sequence, ObjectPosition *position) {
    s16 state;
    KeimaState *owner;

    state = sequence->state;
    owner = sequence->owner;

    switch (state) {
    case KEIMA_SLIDE_WAIT_GALLOP:
        if ((s16)owner->stage != KEIMA_RACE_GALLOP) {
            break;
        }
        sequence->timer = 24;
        sequence->state++;
        break;

    case KEIMA_SLIDE_MOVE:
        position->y.v += WORLD_UNITS(-16);
        if (!(rand() & 7)) {
            spawn_person_radial_effects(position);
        }
        sequence->timer--;
        if (sequence->timer > 0) {
            break;
        }
        sequence->state++;
        break;

    case KEIMA_SLIDE_WAIT_RESET:
        if ((s16)owner->stage < KEIMA_RACE_GALLOP) {
            sequence->state = KEIMA_SLIDE_WAIT_GALLOP;
            position->y.v += WORLD_UNITS(320);
        }
        break;
    }
}
