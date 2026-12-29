#include "town.h"
#include "common.h"
#include "town/person.h"
#include "town/person/motion.h"
#include "shared/direction.h"

/* Turns the person a quarter turn per call until the timer ends, then starts hover_kewne_follower_in_place; a counter
 * below 100 selects move_person_toward_sample. */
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
