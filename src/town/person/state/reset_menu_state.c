#include "common.h"
#include "shared/object_index_slots.h"

#include "town/person/object/initialize_object_entries_api.h"
#include "town/person/object_setup.h"
#include "town/person/state.h"
#include "town/person/object.h"
#include "town/data.h"
#include "town/person/object_slots.h"

/* Resets menu state and switches handlers when the input flags request it. */
void reset_menu_state(TownObjectRecord *menu, ObjectPosition *position, SpriteFrameState *sprite) {
    if (sprite->flags & SPRITE_ANIM_DONE) {
        initialize_object_entries(menu, sprite, person_menu_object_entries);
        object_index_slots[menu->slot].motion_id = 0;
        menu->state_handlers = town_actor_response_state_handlers;
        menu->indexed_handlers = town_actor_response_indexed_handlers;
        menu->animation_tables.as_pv = town_actor_response_animation_tables;
        menu->descriptor = &town_actor_response_descriptor;
        menu->bounds_index = 0;
        apply_object_setup_and_update(menu, position, sprite);
    }
}
