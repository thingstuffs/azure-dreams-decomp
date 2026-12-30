#include "common.h"
#include "shared/object_index_slots.h"
#include "shared/town_person_ids.h"
#include "shared/sprite_frame_state.h"
#include "shared/town_object.h"
#include "town/person.h"
#include "town/person/object.h"
#include "town/person_callbacks_api.h"
#include "town/person/action_heading_tables.h"

#include "town/data.h"

/* Starts the person's eight-tick turn, after which it faces opposite its original heading. */
void start_nico_turn_before_leaving(TownObjectRecord *actor, struct ObjectPosition *unused_position,
                                    SpriteFrameState *sprite) {
    set_direction_animations(actor, sprite, primary_reaction_entries);
    object_index_slots[TOWN_PERSON_NICO].motion_id = 0;
    actor->handler = spin_actor_then_start_nico_reaction;
    actor->timer = 8;
}
