#include "common.h"
#include "shared/town_object.h"
#include "engine/window.h"
#include "town/menu.h"

/* Set the object state and initialize both fields with the generated value. */
void initialize_randomized_scale_timer(TownObjectRecord *object, ObjectPosition *unused_position, SpriteFrameState *unused_sprite) {
    s16 duration;

    object->state_callback = &update_scale_effect_and_advance;
    duration = scale_random_by_limit(0x60) + 0xC0;
    object->work_90 = duration;
    object->timer = duration;
}
