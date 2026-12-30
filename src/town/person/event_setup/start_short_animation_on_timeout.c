#include "common.h"
#include "shared/town_object.h"
#include "town/person/state.h"
#include "town/person.h"

#include "town/person/object/set_direction_animations.h"

/* When the timer ends, shows actor_state_switch_heading_entries for five ticks, then the usual setup. */
void start_short_animation_on_timeout(TownObjectRecord *actor, ObjectPosition *unused_position,
                                      SpriteFrameState *sprite) {
    actor->timer--;
    if (actor->timer <= 0) {
        set_direction_animations(actor, sprite, actor_state_switch_heading_entries);
        actor->handler = &apply_setup_on_timeout_variant_2;
        actor->timer = 5;
    }
}
