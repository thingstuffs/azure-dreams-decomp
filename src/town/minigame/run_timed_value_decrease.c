#include "common.h"
#include "shared/entity.h"
#include "town/person/effects.h"
#include "sdk/libc.h"
#include "town/minigame.h"
#include "town/minigame/keima.h"


/* Runs a 24-tick value decrease with random callbacks, then waits to reset. */
void run_timed_value_decrease(TimedValueDecreaseObject *sequence, ObjectPosition *position)
{
    s16 state;
    KeimaState *owner;

    state = sequence->state;
    owner = sequence->owner;

    switch (state) {
    case 0:
    {

        if ((s16)owner->stage != 3) {
            break;
        }
        state = 0x18;
        sequence->timer = state; sequence->state++;
        break;
    }

    case 1:
        position->y.v += -0x100000;
        if (!(rand() & 7)) {
            spawn_person_radial_effects(position);
        }
        sequence->timer--;
        if ((s16)sequence->timer > 0) {
            break;
        }
        sequence->state++;
        break;

    case 2:
        if ((s16)owner->stage < 3) {
            sequence->state = 0;
            position->y.v += 0x01400000;
        }
        break;
    }
}
