#include "town/person/state_callbacks_api.h"
#include "common.h"
#include "town/person/motion.h"
#include "town/person/state.h"
#include "shared/direction.h"

/* Turns the follower 45 degrees a tick until its timer runs out, then starts a countdown of 20; it can resume
 * following earlier. */
void turn_kewne_follower_by_steps(TownObjectRecord *object) {
    if (object->work_90 < 100) {
        object->state_callback = move_person_toward_sample;
    }
    object->timer--;
    if (object->timer < 0) {
        object->state_callback = update_person_countdown_state;
        object->timer = 20;
        return;
    }
    object->heading += ANGLE_STEP;
}
