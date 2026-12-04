#include "common.h"
#include "slus/imports.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/monster/beldo.h"
#include "engine/scene.h"
#include "dungeon/system.h"



   /* out in update_actor_part_brightness */

typedef struct S_81251000_5 {
    u8 pad_00[0x1];
    u8 unk_01;
    u16 unk_02;
    u8 pad_04[0x2];
    u16 unk_06;
    u8 pad_08[0x2];
    u16 unk_0A;
} S_81251000_5;   /* copy in update_actor_part_brightness */




/* Copies part state, smooths position offsets, and applies phase-dependent brightness. */
void update_actor_part_brightness(AttachedSpriteWithOffsetBody *root_data, ObjectPosition *position_out, SpriteFrameState *part_out)
{
    SVECTOR offset;
    SpriteFrameState *output_part= part_out;
    SpriteFrameState *source_part;
    ObjectNodeHeader *owner;
    S_81251000_5 *transform;
    ObjectPosition *owner_position;
    SpriteFrameState *motion_part;
    s8 phase;

    owner = root_data->owner;
    source_part = owner->sprite;
    owner_position = owner->position;

    if (!(source_part->flags & 0x80)) {
        output_part->flags &= 0xFF7F;
    }

    position_out->x.w.i = owner_position->x.w.i;
    position_out->y.w.i = owner_position->y.w.i;
    position_out->z.w.i = owner_position->z.w.i;

    motion_part = owner->sprite;
    if (resolve_record_orientation_or_fallback(motion_part->source, motion_part, &offset,
                      root_data->offset_id) != 0) {
        position_out->x.w.i +=
            (offset.vx + root_data->previous_offset_x) / 2;
        position_out->y.w.i +=
            (offset.vy + root_data->previous_offset_y) / 2;
        position_out->z.w.i +=
            (offset.vz + root_data->previous_offset_z) / 2;
        root_data->previous_offset_x = offset.vx;
        root_data->previous_offset_y = offset.vy;
        root_data->previous_offset_z = offset.vz;
    }

    transform = output_part->source;
    output_part->scale_x = source_part->scale_x;
    output_part->scale_y = source_part->scale_y;
    output_part->flags = source_part->flags;
    transform->unk_01 &= 0xFE;

    if (root_data->offset_id == 1) {
        phase = source_part->frame_index;
        if (phase < 8) {
            s32 brightness = (phase * 14) + 0x20;

            output_part->color.c.b = brightness;
            output_part->color.c.g = brightness;
            output_part->color.c.r = brightness;
        } else {
            s32 brightness = ((15 - phase) * 14) + 0x20;

            output_part->color.c.b = brightness;
            output_part->color.c.g = brightness;
            output_part->color.c.r = brightness;
        }
        if (!(source_part->flags & 0x8000) &&
            source_part->frame_index == 0xC && source_part->frame_ticks == 1) {
            play_sound_if_enabled(0x709);
        }
    }

    if (root_data->offset_id == 2) {
        phase = source_part->frame_index;
        if (phase < 8) {
            s32 brightness = ((7 - phase) * 14) + 0x20;

            output_part->color.c.b = brightness;
            output_part->color.c.g = brightness;
            output_part->color.c.r = brightness;
        } else {
            s32 brightness = ((phase - 8) * 14) + 0x20;

            output_part->color.c.b = brightness;
            output_part->color.c.g = brightness;
            output_part->color.c.r = brightness;
        }
        if (!(source_part->flags & 0x8000) &&
            source_part->frame_index == 0x4 && source_part->frame_ticks == 1) {
            play_sound_if_enabled(0x709);
        }
    }

    advance_sprite_animation_and_textures(output_part);
    if (owner->flags & 0x8000) {
        NODE_HEADER(root_data)->flags |= 0x8000;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}

