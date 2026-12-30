#include "common.h"
#include "shared/object_index_slots.h"
#include "shared/town_object.h"
#include "town/person/state.h"

#include "town/person/object/set_direction_animations.h"
#include "town/person/action_heading_tables.h"
#include "town/person/object.h"
#include "town/data.h"

/* Start the actor's animation, clear its motion ID and install play_follow_up_animation_when_done. */
void start_two_part_person_animation(TownObjectRecord *actor, ObjectPosition *unused_position,
                                     SpriteFrameState *sprite) {
    set_direction_animations(actor, sprite, person_clear_table_flag_entries);
    object_index_slots[actor->slot].motion_id = 0;
    actor->handler = &play_follow_up_animation_when_done;
}
