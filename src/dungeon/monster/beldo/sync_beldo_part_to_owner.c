#include "common.h"
#include "slus/imports.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "shared/dungeon_moving_views.h"
#include "engine/scene.h"
#include "dungeon/system.h"
#include "dungeon/monster/beldo.h"
#include "shared/object_node.h"

   /* the 0x2 bytes before root in sync_beldo_part_to_owner, addressed as root[-1] */



   /* out in sync_beldo_part_to_owner */

typedef struct S_81263000_5 {
    u8 pad_00[0x1];
    u8 unk_01;
    u16 unk_02;
    u8 pad_04[0x2];
    u16 unk_06;
    u8 pad_08[0x2];
    u16 unk_0A;
} S_81263000_5;   /* copy in sync_beldo_part_to_owner */



/* Update part position, shading, and flags from its owner. */
void sync_beldo_part_to_owner(AttachedSpriteWithOffsetBody *root, ObjectPosition *output_pos, SpriteFrameState *target_data)
{
    SVECTOR offset;
    SpriteFrameState *position_data;
    SpriteFrameState *target_part= target_data;
    ObjectNodeHeader *owner;
    S_81263000_5 *pos_data;
    ObjectPosition *owner_position;
    SpriteFrameState *motion_part;
    s8 phase;
    s16 shade_a;
    s32 reverse_phase;

    owner = root->owner;
    position_data = owner->sprite;
    owner_position = owner->position;

    if (!(position_data->flags & 0x80)) {
        target_part->flags &= 0xFF7F;
    }

    output_pos->x.w.i = owner_position->x.w.i;
    output_pos->y.w.i = owner_position->y.w.i;
    output_pos->z.w.i = owner_position->z.w.i;

    motion_part = owner->sprite;
    if (resolve_record_orientation_or_fallback(motion_part->source, motion_part, &offset,
                      root->offset_id) != 0) {
        output_pos->x.w.i +=
            (offset.vx + root->previous_offset_x) / 2;
        output_pos->y.w.i +=
            (offset.vy + root->previous_offset_y) / 2;
        output_pos->z.w.i +=
            (offset.vz + root->previous_offset_z) / 2;
        root->previous_offset_x = offset.vx;
        root->previous_offset_y = offset.vy;
        root->previous_offset_z = offset.vz;
    }

    pos_data = target_part->source;
    target_part->scale_x = position_data->scale_x;
    target_part->scale_y = position_data->scale_y;
    target_part->flags = position_data->flags;
    pos_data->unk_01 &= 0xFE;

    if (root->offset_id == 1) {
        phase = position_data->frame_index;
        if (phase < 8) {
            shade_a = (phase * 14) + 0x20;
            target_part->color.c.b = shade_a;
            target_part->color.c.g = shade_a;
            target_part->color.c.r = shade_a;
        } else {
            shade_a = ((15 - phase) * 14) + 0x20;
            target_part->color.c.b = shade_a;
            target_part->color.c.g = shade_a;
            target_part->color.c.r = shade_a;
        }
        if (!(position_data->flags & 0x8000) &&
            position_data->frame_index == 0xC && position_data->frame_ticks == 1) {
            play_sound_if_enabled(0x709);
        }
    }

    if (root->offset_id == 2) {
        phase = position_data->frame_index;
        if (phase < 8) {
            reverse_phase = 7;
            reverse_phase -= phase;
        } else {
            reverse_phase = phase - 8;
        }
        {
            s32 shade =
                ((reverse_phase * 7) * 2) + 0x20;

            target_part->color.c.b = shade;
            target_part->color.c.g = shade;
            target_part->color.c.r = shade;
        }
        if (!(position_data->flags & 0x8000) &&
            position_data->frame_index == 0x4 && position_data->frame_ticks == 1) {
            play_sound_if_enabled(0x709);
        }
    }

    advance_sprite_animation_and_textures(target_part);
    if (owner->flags & 0x8000) {
        NODE_HEADER(root)->flags |= 0x8000;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}

