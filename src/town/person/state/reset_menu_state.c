#include "common.h"
#include "shared/object_index_slots.h"

#include "town/person/object/initialize_object_entries_api.h"
#include "town/person/object_setup.h"
#include "town/person/state.h"
#include "town/person/object.h"
#include "town/data.h"
extern s32 town_actor_response_animation_tables[];
extern PersonDescriptor town_actor_response_descriptor;
extern s32 town_actor_response_state_handlers[];
extern TownIndexedHandler town_actor_response_indexed_handlers[];

/* Resets menu state and switches handlers when the input flags request it. */
void reset_menu_state(TownObjectRecord *menu, ObjectPosition *update_arg, SpriteFrameState *input) {
    if (input->flags & 0x6000) {
        initialize_object_entries(menu, input, person_menu_object_entries);
        object_index_slots[menu->slot].motion_id = 0;
        menu->state_handlers = town_actor_response_state_handlers;
        menu->indexed_handlers = town_actor_response_indexed_handlers;
        menu->animation_tables.as_pv = town_actor_response_animation_tables;
        menu->descriptor = &town_actor_response_descriptor;
        menu->bounds_index = 0;
        apply_object_setup_and_update(menu, update_arg, input);
    }
}
