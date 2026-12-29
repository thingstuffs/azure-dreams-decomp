#include "shared/sprite_frame_state.h"
#include "common.h"
#include "town/person/state.h"
#include "town/person.h"



/* Turns the person's collider on and starts its random colors, with a timer of 21. */
void start_person_color_flash(TownObjectRecord *object, SceneCollider *collider) {
    collider->active = 1;
    object->state_callback = &randomize_person_color;
    object->timer = 0x15;
}
