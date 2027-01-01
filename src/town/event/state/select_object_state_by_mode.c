#include "common.h"
#include "shared/sprite_frame_state.h"
#include "town/scene/list_setup.h"
#include "town/event/object_setup.h"
#include "shared/dungeon_effect_views.h"
#include "town/scene.h"
#include "town/event/state.h"

#include "town/data.h"

   /* Use default commands and common handlers for state zero. Otherwise use alternate commands, a mode 3 collider
    * and an idle callback. */
void select_object_state_by_mode(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite,
                                 s32 *default_commands, s32 *alternate_commands, struct CollisionBounds *bounds) {
    u8 mode = object->state_index;

    if (mode != 0) {
        sprite->source = alternate_commands;
        init_scene_collider_face_no_carry(&object->collider.head, position, bounds);
        init_optional_object_state(object, position, sprite, NULL);
        return;
    }
    sprite->source = default_commands;
    init_scene_list_node(&object->collider.head, position, bounds);
    init_optional_object_state(object, position, sprite, common_object_state_handlers);
}
