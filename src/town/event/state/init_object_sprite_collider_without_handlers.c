#include "common.h"
#include "town/scene/list_setup.h"
#include "shared/sprite_frame_state.h"
#include "town/event/object_setup.h"
#include "town/scene.h"
#include "town/event/state.h"
#include "town/data.h"

// Sets up an object with the selector sprite, a mode 3 collider and a state callback that does nothing.
void init_object_sprite_collider_without_handlers(TownObjectRecord *object, ObjectPosition *position,
                                                  SpriteFrameState *sprite) {
    sprite->source = selector_object_sprite_source;
    init_scene_collider_face_no_carry(&object->collider.head, position, &town_object_collision_bounds);
    init_optional_object_state(object, position, sprite, NULL);
}
