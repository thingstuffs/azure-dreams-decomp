#include "town/person/state_callbacks_api.h"
#include "common.h"
#include "town/person/motion.h"
#include "town.h"
#include "town/person/state.h"

/* Updates the state from the value and countdown, resetting an expired timer to ten. */
void update_person_countdown_state(TownObjectRecord *object) {
    if (object->work_90 < 100) {
        object->state_callback = move_person_toward_sample;
    }
    object->timer--;
    if (object->timer < 0) {
        object->state_callback = turn_kewne_follower_back_by_quarters;
        object->timer = 10;
    }
}
