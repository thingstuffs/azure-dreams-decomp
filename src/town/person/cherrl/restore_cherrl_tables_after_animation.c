#include "common.h"
#include "shared/object_index_slots.h"

#include "town/person/object/set_direction_animations.h"
#include "town/person/object_setup.h"
#include "town/person/state.h"
#include "town/person/object.h"
#include "town/data.h"
#include "town/person/object_slots.h"

/* Once the animation loops or ends, switches the person back to the response handlers, animations and descriptor and
 * sets it up. */
void restore_cherrl_tables_after_animation(TownObjectRecord *object, ObjectPosition *position,
                                           SpriteFrameState *sprite) {
    if (sprite->flags & SPRITE_ANIM_DONE) {
        set_direction_animations(object, sprite, cherrl_in_bed_animation_entries);
        object_index_slots[object->slot].motion_id = 0;
        object->state_handlers = town_actor_response_state_handlers;
        object->indexed_handlers = town_actor_response_indexed_handlers;
        object->animation_tables.lists = town_actor_response_animation_tables;
        object->descriptor = &town_actor_response_descriptor;
        object->bounds_index = TOWN_BOUNDS_STANDARD;
        reset_person_animation_and_script_handler(object, position, sprite);
    }
}
