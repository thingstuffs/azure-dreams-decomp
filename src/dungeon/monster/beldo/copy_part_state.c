#include "common.h"
#include "shared/sprite_part_command.h"
#include "slus/imports.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/monster/beldo.h"
#include "engine/scene.h"
#include "dungeon/system.h"
#include "shared/object_node.h"

/* Keeps Beldo's sprite part at its owner's position plus the average of the current and previous attachment offsets
 * when available. Copies scale and flags and shades parts 1 and 2 by the owner's animation frame. */
void sync_beldo_part_to_owner_copy_a(AttachedSpriteWithOffsetBody *root, ObjectPosition *out_pos, SpriteFrameState *dst_part)
{
    SVECTOR pos_offset;
    ObjectNodeHeader *owner;
    SpritePartCommand *command;
    ObjectPosition *owner_position;
    SpriteFrameState *motion_part;
    SpriteFrameState *owner_sprite;
    s8 phase;

    owner = root->owner;
    owner_sprite = owner->sprite;
    owner_position = owner->position;

    if (!(owner_sprite->flags & SPRITE_HIDDEN)) {
        dst_part->flags &= ~SPRITE_HIDDEN;
    }

    out_pos->x.w.i = owner_position->x.w.i;
    out_pos->y.w.i = owner_position->y.w.i;
    out_pos->z.w.i = owner_position->z.w.i;

    motion_part = owner->sprite;
    if (get_sprite_attachment_offset(motion_part->source, motion_part, &pos_offset,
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

    command = dst_part->source;
    dst_part->scale_x = owner_sprite->scale_x;
    dst_part->scale_y = owner_sprite->scale_y;
    dst_part->flags = owner_sprite->flags;
    command->code &= ~GPU_CODE_RAW_TEXTURE;

    if (root->offset_id == 1) {
        phase = owner_sprite->frame_index;
        if (phase < 8) {
            s32 brightness = (phase * 14) + 0x20;

            dst_part->color.c.r = dst_part->color.c.g = dst_part->color.c.b = brightness;
        } else {
            s32 brightness = ((15 - phase) * 14) + 0x20;

            dst_part->color.c.r = dst_part->color.c.g = dst_part->color.c.b = brightness;
        }
        if (!(owner_sprite->flags & SPRITE_OFFSCREEN) &&
            owner_sprite->frame_index == 0xC && owner_sprite->frame_ticks == 1) {
            play_sound_if_enabled(0x709);
        }
    }

    if (root->offset_id == 2) {
        phase = owner_sprite->frame_index;
        if (phase < 8) {
            s32 brightness = ((7 - phase) * 14) + 0x20;

            dst_part->color.c.r = dst_part->color.c.g = dst_part->color.c.b = brightness;
        } else {
            s32 brightness = ((phase - 8) * 14) + 0x20;

            dst_part->color.c.r = dst_part->color.c.g = dst_part->color.c.b = brightness;
        }
        if (!(owner_sprite->flags & SPRITE_OFFSCREEN) &&
            owner_sprite->frame_index == 0x4 && owner_sprite->frame_ticks == 1) {
            play_sound_if_enabled(0x709);
        }
    }

    advance_sprite_animation_and_textures(dst_part);
    if (owner->flags & NODE_REMOVE) {
        NODE_MARK_REMOVE(root);
    }
}

