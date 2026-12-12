#include "common.h"
#include "shared/sprite_frame_state.h"
#include "town/person.h"
#include "town/person/state.h"
#include "town/person/object.h"

extern u8 town_actor_slots_70_to_73_shared_animation_tables[];
extern u8 town_actor_slots_70_to_73_shared_descriptor[];
extern u8 town_actor_slots_70_to_73_shared_state_handlers[];
extern u8 town_actor_slots_70_to_73_shared_indexed_handlers[];

// Configure the context for ID 0x27, then clear state word 9 and flag 0x100.
void initialize_scene_slot_39(TownObjectRecord *context, ObjectPosition *unused, struct SpriteFrameState *stateWords) {
    register_object_slot_with_tables(context, 0x27, town_actor_slots_70_to_73_shared_state_handlers, town_actor_slots_70_to_73_shared_indexed_handlers, town_actor_slots_70_to_73_shared_animation_tables,
                  town_actor_slots_70_to_73_shared_descriptor);
    stateWords->clut = 0;
    stateWords->flags &= ~0x100;
}
