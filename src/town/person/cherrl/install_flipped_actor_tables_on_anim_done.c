#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_index_slots.h"

#include "town/person/object/set_direction_animations.h"
#include "town/person/object_setup.h"
#include "town/person/state.h"
#include "town/person/object.h"
#include "town/data.h"
#include "town/person/object_slot_context_g00665.h"

/* Once the animation loops or ends, switch the person to the mode 13 handlers, animations and descriptor, with
 * inverted mirroring. */
void install_flipped_actor_tables_on_anim_done(TownObjectRecord *object, ObjectPosition *position,
                                               SpriteFrameState *sprite) {
    if (sprite->flags & SPRITE_ANIM_DONE) {
        set_direction_animations(object, sprite, cherrl_in_bed_animation_entries);
        object_index_slots[object->slot].motion_id = 0;
        object->state_handlers = town_actor_mode_13_state_handlers;
        object->indexed_handlers = town_actor_mode_13_indexed_handlers;
        object->animation_tables.lists = town_actor_mode_13_animation_tables;
        object->descriptor = &town_actor_mode_13_descriptor;
        object->bounds_index = TOWN_BOUNDS_CHERRL;
        object->flip_inverted |= 1;
        reset_person_animation_and_script_handler(object, position, sprite);
    }
}
