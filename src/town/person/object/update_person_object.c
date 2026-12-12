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

typedef void (*PersonStateUpdate)(TownObjectRecord *, TownObjectRecord *, ObjectPosition *, SpriteFrameState *);

/* Updates an object and its display state, or removes it when requested. */
void update_person_object(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *display) {
    s32 frame_index;
    u8 *active_flag;

    if (classify_object_against_bounds(object, position) != 0) {
        unlink_scene_list_node(object);
        active_flag = object->spawn_active;
        if (active_flag != 0) {
            *active_flag = 0;
        }
        unlink_node_if_registered(object);
        NODE_HEADER(object)->flags |= 0x8000;
        object_flag_block.flags = object_flag_block.flags | OBJECT_REMOVE_PENDING;
        return;
    }
    update_state_when_active(position);
    ((PersonStateUpdate)object->state_callback.as_pm)(object, object, position, display);
    if (!(NODE_HEADER(object)->flags & 0x8000)) {
        s16 *direction_index = (s16 *)&object->direction_index;

        frame_index = quantize_heading_to_sector(object->heading, object->direction_count);
        if (*direction_index != frame_index) {
            select_record_entry_and_value(display, ((void **)object->direction_animations)[frame_index], display->frame_index);
            *direction_index = frame_index;
        }
        {
            s32 display_flags;

            if ((check_heading_past_half_sector(object->heading, object->direction_count) << 0x10) != 0) {
                display_flags = display->flags | 1;
            } else {
                display_flags = display->flags & 0xFFFE;
            }
            display->flags = (u16) display_flags;
        }
        advance_sprite_animation_and_textures(display);
    }
}
