#include "common.h"
#include "slus/imports.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/monster/beldo.h"
#include "engine/scene.h"
#include "dungeon/system.h"
#include "shared/object_node.h"

   /* the 0x2 bytes before root in copy_part_state, addressed as root[-1] */



   /* out in copy_part_state */

typedef struct S_81257000_5 {
    u8 pad_00[0x1];
    u8 unk_01;
    u16 unk_02;
    u8 pad_04[0x2];
    u16 unk_06;
    u8 pad_08[0x2];
    u16 unk_0A;
} S_81257000_5;   /* copy in copy_part_state */




/* Copies part state, applies averaged position offsets, and updates phase-based shading. */
void copy_part_state(AttachedSpriteWithOffsetBody *root, ObjectPosition *out_pos, SpriteFrameState *dst_part_arg)
{
    SVECTOR pos_offset;
    SpriteFrameState *dst_part= dst_part_arg;
    ObjectNodeHeader *owner;
    S_81257000_5 *part_data;
    ObjectPosition *owner_position;
    SpriteFrameState *motion_part;
    SpriteFrameState *owner_sprite;
    s8 phase;

    owner = root->owner;
    owner_sprite = owner->sprite;
    owner_position = owner->position;

    if (!(owner_sprite->flags & 0x80)) {
        dst_part->flags &= 0xFF7F;
    }

    out_pos->x.w.i = owner_position->x.w.i;
    out_pos->y.w.i = owner_position->y.w.i;
    out_pos->z.w.i = owner_position->z.w.i;

    motion_part = owner->sprite;
    if (resolve_record_orientation_or_fallback(motion_part->source, motion_part, &pos_offset,
                      root->offset_id) != 0) {
        out_pos->x.w.i +=
            (pos_offset.vx + root->previous_offset_x) / 2;
        out_pos->y.w.i +=
            (pos_offset.vy + root->previous_offset_y) / 2;
        out_pos->z.w.i +=
            (pos_offset.vz + root->previous_offset_z) / 2;
        root->previous_offset_x = pos_offset.vx;
        root->previous_offset_y = pos_offset.vy;
        root->previous_offset_z = pos_offset.vz;
    }

    part_data = dst_part->source;
    dst_part->scale_x = owner_sprite->scale_x;
    dst_part->scale_y = owner_sprite->scale_y;
    dst_part->flags = owner_sprite->flags;
    part_data->unk_01 &= 0xFE;

    if (root->offset_id == 1) {
        phase = owner_sprite->frame_index;
        if (phase < 8) {
            s32 brightness = (phase * 14) + 0x20;

            dst_part->color.c.b = brightness;
            dst_part->color.c.g = brightness;
            dst_part->color.c.r = brightness;
        } else {
            s32 brightness = ((15 - phase) * 14) + 0x20;

            dst_part->color.c.b = brightness;
            dst_part->color.c.g = brightness;
            dst_part->color.c.r = brightness;
        }
        if (!(owner_sprite->flags & 0x8000) &&
            owner_sprite->frame_index == 0xC && owner_sprite->frame_ticks == 1) {
            play_sound_if_enabled(0x709);
        }
    }

    if (root->offset_id == 2) {
        phase = owner_sprite->frame_index;
        if (phase < 8) {
            s32 brightness = ((7 - phase) * 14) + 0x20;

            dst_part->color.c.b = brightness;
            dst_part->color.c.g = brightness;
            dst_part->color.c.r = brightness;
        } else {
            s32 brightness = ((phase - 8) * 14) + 0x20;

            dst_part->color.c.b = brightness;
            dst_part->color.c.g = brightness;
            dst_part->color.c.r = brightness;
        }
        if (!(owner_sprite->flags & 0x8000) &&
            owner_sprite->frame_index == 0x4 && owner_sprite->frame_ticks == 1) {
            play_sound_if_enabled(0x709);
        }
    }

    advance_sprite_animation_and_textures(dst_part);
    if (owner->flags & 0x8000) {
        NODE_HEADER(root)->flags |= 0x8000;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}

