#include "town/scene/object.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "town/person/object.h"
#include "town/scene.h"
#include "town/person/object_slots.h"

void initialize_scene_slot_forty_sprite(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    register_object_slot_with_tables(object, 40, town_actor_slots_70_to_73_shared_state_handlers, town_actor_slots_70_to_73_shared_indexed_handlers, town_actor_slots_70_to_73_shared_animation_tables, town_actor_slots_70_to_73_shared_descriptor);
    sprite->clut = 2;
    sprite->flags &= ~SPRITE_OWN_CLUT;
}
