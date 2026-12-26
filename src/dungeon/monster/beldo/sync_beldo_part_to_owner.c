#include "common.h"
#include "shared/sprite_part_command.h"
#include "slus/imports.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "shared/dungeon_moving_views.h"
#include "engine/scene.h"
#include "dungeon/system.h"
#include "dungeon/monster/beldo.h"
#include "shared/object_node.h"

/* Update part position, shading, and flags from its owner. */
void sync_beldo_part_to_owner(AttachedSpriteWithOffsetBody *root, ObjectPosition *output_pos, SpriteFrameState *sprite)
{
    SVECTOR offset;
    SpriteFrameState *owner_sprite;
    SpriteFrameState *target_part = sprite;
    ObjectNodeHeader *owner;
    SpritePartCommand *command;
    ObjectPosition *owner_position;
    SpriteFrameState *motion_part;
    s8 phase;
    s16 shade_a;
    s32 reverse_phase;

    owner = root->owner;
    owner_sprite = owner->sprite;
    owner_position = owner->position;

    if (!(owner_sprite->flags & SPRITE_HIDDEN)) {
        target_part->flags &= ~SPRITE_HIDDEN;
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

    command = target_part->source;
    target_part->scale_x = owner_sprite->scale_x;
    target_part->scale_y = owner_sprite->scale_y;
    target_part->flags = owner_sprite->flags;
    command->code &= ~GPU_CODE_RAW_TEXTURE;

    if (root->offset_id == 1) {
        phase = owner_sprite->frame_index;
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
        if (!(owner_sprite->flags & SPRITE_OFFSCREEN) &&
            owner_sprite->frame_index == 0xC && owner_sprite->frame_ticks == 1) {
            play_sound_if_enabled(0x709);
        }
    }

    if (root->offset_id == 2) {
        s32 shade;

        phase = owner_sprite->frame_index;
        if (phase < 8) {
            reverse_phase = 7;
            reverse_phase -= phase;
        } else {
            reverse_phase = phase - 8;
        }
        shade =
            ((reverse_phase * 7) * 2) + 0x20;

        target_part->color.c.b = shade;
        target_part->color.c.g = shade;
        target_part->color.c.r = shade;
        if (!(owner_sprite->flags & SPRITE_OFFSCREEN) &&
            owner_sprite->frame_index == 0x4 && owner_sprite->frame_ticks == 1) {
            play_sound_if_enabled(0x709);
        }
    }

    advance_sprite_animation_and_textures(target_part);
    if (owner->flags & NODE_REMOVE) {
        NODE_MARK_REMOVE(root);
    }
}

