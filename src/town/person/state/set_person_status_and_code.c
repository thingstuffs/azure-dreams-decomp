#include "shared/sprite_frame_state.h"
#include "common.h"
#include "town/person/state.h"
#include "town/person.h"



/* Activate the collider and initialize the context's data pointer and code. */
void set_person_status_and_code(TownObjectRecord *object, SceneCollider *collider) {
    collider->active = 1;
    object->state_callback = &randomize_person_color;
    object->timer = 0x15;
}
