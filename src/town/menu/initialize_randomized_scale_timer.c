#include "common.h"
#include "shared/town_object.h"
#include "engine/window.h"
#include "town/menu.h"

/* Start the scale update and set both the initial and remaining duration to the same random value from 192 to 287
 * ticks. */
void init_randomized_scale_timer(TownObjectRecord *object, ObjectPosition *unused_position,
                                 SpriteFrameState *unused_sprite) {
    s16 duration;

    object->state_callback = &update_scale_effect_and_advance;
    duration = scale_random_by_limit(96) + 192;
    object->work_90 = duration;
    object->timer = duration;
}
