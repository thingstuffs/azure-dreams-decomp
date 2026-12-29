#include "town/person/state_callbacks_api.h"
#include "common.h"
#include "town/person/motion.h"
#include "town.h"
#include "town/person/state.h"

/* Resume following if work_90 is below 100. If the timer goes negative, turn back by quarters instead and reset the
 * timer to 10. */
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
