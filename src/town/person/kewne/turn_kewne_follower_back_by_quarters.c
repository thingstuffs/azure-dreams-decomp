#include "town.h"
#include "common.h"
#include "town/person.h"
#include "town/person/motion.h"
#include "shared/direction.h"

/* Decrement the timer. If it goes negative, switch to hovering, set the timer to 150 and skip the turn. Otherwise
 * turn back a quarter turn and resume following if work_90 is below 100. */
void turn_kewne_follower_back_by_quarters(TownObjectRecord *object) {
    if (object->work_90 < 100) {
        object->state_callback = move_person_toward_sample;
    }
    object->timer--;
    if (object->timer < 0) {
        object->state_callback = hover_kewne_follower_in_place;
        object->timer = 150;
        return;
    }
    object->heading -= ANGLE_QUARTER_TURN;
}
