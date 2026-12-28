#include "town/person/object.h"
#include "common.h"
#include "town/person.h"
#include "shared/sprite_frame_state.h"
#include "town/system/object_hooks.h"
#include "shared/town_object.h"

#include "shared/object_index_slots.h"


/* Load the animations, clear the motion ID and have spawn_effect_after_timeout create a bouncing effect after 21
 * ticks. */
void start_effect_spawn_countdown(TownObjectRecord *actor, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    set_direction_animations(actor, sprite, effect_spawn_countdown_entries);
    object_index_slots[actor->slot].motion_id = 0;
    actor->handler = spawn_effect_after_timeout;
    actor->timer = 21;
}
