#include "common.h"
#include "shared/sprite_frame_state.h"
#include "town/person.h"
#include "town/person/state.h"
#include "town/person/object.h"
#include "town/person/object_slots.h"

// Configure the context for ID 0x27, then clear state word 9 and flag 0x100.
void initialize_scene_slot_39(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *sprite) {
    register_object_slot_with_tables(object, 0x27, town_actor_slots_70_to_73_shared_state_handlers, town_actor_slots_70_to_73_shared_indexed_handlers, town_actor_slots_70_to_73_shared_animation_tables,
                  town_actor_slots_70_to_73_shared_descriptor);
    sprite->clut = 0;
    sprite->flags &= ~SPRITE_OWN_CLUT;
}
