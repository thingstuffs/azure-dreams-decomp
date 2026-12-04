#include "shared/actor_status_flags.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_ids.h"
#include "common.h"
#include "slus/imports.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/monster/beldo.h"
#include "engine/scene.h"
#include "shared/object_node.h"
#include "dungeon/system.h"


   /* out in func_8014C898 */

typedef struct S_81275000_5 {
    u8 pad_00[0x1];
    u8 unk_01;
    u16 unk_02;
    u8 pad_04[0x2];
    u16 unk_06;
    u8 pad_08[0x2];
    u16 unk_0A;
} S_81275000_5;   /* copy in func_8014C898 */




/* Updates part position, brightness, and flags from the owner and motion state. */
void update_beldo_attached_part(AttachedSpriteWithOffsetBody *root_data, ObjectPosition *position_data, SpriteFrameState *render_data)
{
    SVECTOR motion_offset;
    SpriteFrameState *render_part= render_data;
    SpriteFrameState *source_pos;
    ObjectNodeHeader *owner;
    S_81275000_5 *transform;
    ObjectPosition *owner_position;
    SpriteFrameState *motion_part;
    s8 phase;

    owner = root_data->owner;
    source_pos = owner->sprite;
    owner_position = owner->position;

    if (!(source_pos->flags & 0x80)) {
        render_part->flags &= 0xFF7F;
    }

    position_data->x.w.i = owner_position->x.w.i;
    position_data->y.w.i = owner_position->y.w.i;
    position_data->z.w.i = owner_position->z.w.i;

    motion_part = owner->sprite;
    if (resolve_record_orientation_or_fallback(motion_part->source, motion_part, &motion_offset,
                      root_data->offset_id) != 0) {
        position_data->x.w.i +=
            (motion_offset.vx + root_data->previous_offset_x) / 2;
        position_data->y.w.i +=
            (motion_offset.vy + root_data->previous_offset_y) / 2;
        position_data->z.w.i +=
            (motion_offset.vz + root_data->previous_offset_z) / 2;
        root_data->previous_offset_x = motion_offset.vx;
        root_data->previous_offset_y = motion_offset.vy;
        root_data->previous_offset_z = motion_offset.vz;
    }

    transform = render_part->source;
    render_part->scale_x = source_pos->scale_x;
    render_part->scale_y = source_pos->scale_y;
    render_part->flags = source_pos->flags;
    transform->unk_01 &= 0xFE;

    if (root_data->offset_id == 1) {
        phase = source_pos->frame_index;
        {
            s32 intensity;

            if (phase < 8) {
                intensity = (phase * 14) + 0x20;
            } else {
                intensity = ((15 - phase) * 14) + 0x20;
            }
            render_part->color.c.b = intensity;
            render_part->color.c.g = intensity;
            render_part->color.c.r = intensity;
        }
        if (!(source_pos->flags & 0x8000) &&
            source_pos->frame_index == 0xC && source_pos->frame_ticks == 1) {
            play_sound_if_enabled(0x709);
        }
    }

    if (root_data->offset_id == 2) {
        phase = source_pos->frame_index;
        {
            s32 intensity;

            if (phase < 8) {
                intensity = ((7 - phase) * 14) + 0x20;
            } else {
                intensity = ((phase - 8) * 14) + 0x20;
            }
            render_part->color.c.b = intensity;
            render_part->color.c.g = intensity;
            render_part->color.c.r = intensity;
        }
        if (!(source_pos->flags & 0x8000) &&
            source_pos->frame_index == 0x4 && source_pos->frame_ticks == 1) {
            play_sound_if_enabled(0x709);
        }
    }

    advance_sprite_animation_and_textures(render_part);
    if (owner->flags & 0x8000) {
        NODE_HEADER(root_data)->flags |= 0x8000;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}

