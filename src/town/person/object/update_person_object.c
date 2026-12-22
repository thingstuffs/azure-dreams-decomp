#include "town/menu.h"
#include "common.h"
#include "engine/node/registration.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/town_object.h"
#include "town/player/state_fields.h"
#include "slus.h"
#include "town/scene/object/unlink_scene_list_node_api.h"
#include "town/person.h"
#include "town/scene/object.h"
#include "town/person/object.h"
#include "engine/node.h"


/* Updates an object and its display state, or removes it when requested. */
void update_person_object(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *display) {
    s32 frame_index;
    TownSpawnEntry *spawn_entry;

    if (classify_object_against_bounds(object, position) != 0) {
        unlink_scene_list_node(object);
        spawn_entry = object->spawn_entry;
        if (spawn_entry != 0) {
            spawn_entry->active = 0;
        }
        unlink_node_if_registered(object);
        NODE_HEADER(object)->flags |= NODE_REMOVE;
        object_flag_block.flags = object_flag_block.flags | OBJECT_REMOVE_PENDING;
        return;
    }
    update_state_when_active(position);
    object->state_callback(object, object, position, display);
    if (!(NODE_HEADER(object)->flags & NODE_REMOVE)) {
        s32 display_flags;
        s16 *direction_index = (s16 *)&object->direction_index;

        frame_index = quantize_heading_to_sector(object->heading, object->direction_count);
        if (*direction_index != frame_index) {
            select_record_entry_and_value(display, ((void **)object->direction_animations)[frame_index], display->frame_index);
            *direction_index = frame_index;
        }

        if (check_heading_past_half_sector(object->heading, object->direction_count) != 0) {
            display_flags = display->flags | SPRITE_FLIP_X;
        } else {
            display_flags = display->flags & ~SPRITE_FLIP_X;
        }
        display->flags = (u16) display_flags;
        advance_sprite_animation_and_textures(display);
    }
}
