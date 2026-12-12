#include "town/scene/object.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "town/person/object.h"
#include "town/scene.h"

extern s32 town_actor_response_state_handlers[];
extern TownIndexedHandler town_actor_response_indexed_handlers[];
extern s32 town_actor_response_animation_tables[];
extern PersonDescriptor town_actor_response_descriptor;

void initialize_scene_slot_thirteen(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    register_object_slot_with_tables(object, 13, town_actor_response_state_handlers, town_actor_response_indexed_handlers, town_actor_response_animation_tables, &town_actor_response_descriptor);
}
