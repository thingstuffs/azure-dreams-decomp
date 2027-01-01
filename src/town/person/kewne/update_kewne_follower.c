#include "town/person/state_updates.h"
#include "engine/node/registration.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity_objects.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "engine/script.h"
#include "town/person.h"

#include "town/system/sprite_animation_hold_and_frame_selection.h"

#include "shared/gpu_packets.h"
#include "town/system.h"
#include "engine/node.h"
#include "shared/pad_state.h"

/* Tracks idle time, runs the person's callback, and updates the sprite for its heading and mirror flag. */
void update_kewne_follower(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    GameWork *work = &g_game_work;
    Fixed1616 last_position[6];
    s32 direction_index;
    u16 sprite_flags;

    if (scene_object_list_anchor.update_callback == NULL) {
        unlink_node_if_registered(object);
        NODE_MARK_REMOVE(object);
        return;
    }

    load_position_history_entry(last_position, FOLLOWER_NEWEST);
    if (last_position[0].w.i != view_reference_entity.x.w.i || last_position[1].w.i != view_reference_entity.y.w.i ||
        last_position[2].w.i != view_reference_entity.z.w.i || is_runtime_script_or_map_change_pending() != 0 ||
        (work->controller.held & PAD_DIRECTIONS) != 0) {
        push_position_history();
        object->work_90 = 0;
    } else {
        object->work_90++;
        if (object->work_90 > 100) {
            object->work_90 = 100;
        }
    }
    object->state_callback(object, position, sprite);
    if ((NODE_HEADER(object)->flags & NODE_REMOVE) != 0) {
        return;
    }

    direction_index = quantize_heading_to_sector(object->heading, object->direction_count);
    if (object->direction_index != direction_index) {
        clear_animation_hold_and_select_sprite_frame(object, sprite, object->direction_animations[direction_index],
                                                     sprite->frame_index);
        object->direction_index = direction_index;
    }

    if ((object->flip_inverted & 1) == 0) {
        if (check_heading_needs_sprite_flip(object->heading,
                                            object->direction_count) == 0) {
            sprite_flags = sprite->flags;
                         /* sprite->flags is read separately in each branch, to match the original. */
            sprite_flags -= sprite_flags & SPRITE_FLIP_X;
        } else {
            sprite_flags = sprite->flags | SPRITE_FLIP_X;
        }
    } else {
        if (check_heading_needs_sprite_flip(object->heading,
                                            object->direction_count) != 0) {
            sprite_flags = sprite->flags;

            sprite_flags &= ~SPRITE_FLIP_X;
        } else {
            sprite_flags = sprite->flags | SPRITE_FLIP_X;
        }
    }

         /* sprite->flags is stored once after the branches, to match the original. */
    sprite->flags = sprite_flags;
    advance_sprite_unless_held(object, sprite, 0, 0);
}
