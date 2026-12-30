#include "common.h"
#include "shared/sprite_part_command.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/stale_bank_imports.h"
#include "dungeon/data.h"
#include "dungeon/monster/beldo_old.h"
#include "dungeon/monster/beldo.h"
#include "engine/scene.h"
#include "shared/object_node.h"
#include "shared/object_node_flags.h"
#include "shared/audio_commands.h"

/* Copies part state and applies smoothed position offsets and phase-dependent shading. */
void sync_old_beldo_part_to_owner(AttachedSpriteWithOffsetBody *attachment, ObjectPosition *output_transform,
                                  SpriteFrameState *target_part) {
    SVECTOR offset;
    ObjectNodeHeader *owner;
    SpriteFrameState *owner_part;
    SpritePartCommand *command;
    ObjectPosition *owner_position;
    SpriteFrameState *motion_part;
    s8 phase;

    owner = attachment->owner;
    owner_part = owner->sprite;
    owner_position = owner->position;

    if (!(owner_part->flags & SPRITE_HIDDEN)) {
        target_part->flags &= ~SPRITE_HIDDEN;
    }

    output_transform->x.w.i = owner_position->x.w.i;
    output_transform->y.w.i = owner_position->y.w.i;
    output_transform->z.w.i = owner_position->z.w.i;

    motion_part = owner->sprite;
    if (beldo_old_get_sprite_attachment_offset(motion_part->source, motion_part, &offset,
                                               attachment->offset_id) != NULL) {
        output_transform->x.w.i +=
            (offset.vx + attachment->previous_offset_x) / 2;
        output_transform->y.w.i +=
            (offset.vy + attachment->previous_offset_y) / 2;
        output_transform->z.w.i +=
            (offset.vz + attachment->previous_offset_z) / 2;
        attachment->previous_offset_x = offset.vx;
        attachment->previous_offset_y = offset.vy;
        attachment->previous_offset_z = offset.vz;
    }

    command = target_part->source;
    target_part->scale_x = owner_part->scale_x;
    target_part->scale_y = owner_part->scale_y;
    target_part->flags = owner_part->flags;
    command->code &= ~GPU_CODE_RAW_TEXTURE;

    if (attachment->offset_id == BELDO_PART_BRIGHTEN_FIRST) {
        phase = owner_part->frame_index;
        if (phase < 8) {
            s32 brightness =
                (phase * 14) + 0x20;

            target_part->color.c.r = target_part->color.c.g = target_part->color.c.b = brightness;
        } else {
            s32 brightness =
                ((15 - phase) * 14) + 0x20;

            target_part->color.c.r = target_part->color.c.g = target_part->color.c.b = brightness;
        }
        if (!(owner_part->flags & SPRITE_OFFSCREEN) &&
            owner_part->frame_index == BELDO_BRIGHTEN_FIRST_CUE_FRAME && owner_part->frame_ticks == 1) {
            beldo_old_play_sound_if_enabled(AUDIO_BELDO_PART);
        }
    }

    if (attachment->offset_id == BELDO_PART_DIM_FIRST) {
        phase = owner_part->frame_index;
        if (phase < 8) {
            s32 brightness =
                ((7 - phase) * 14) + 0x20;

            target_part->color.c.r = target_part->color.c.g = target_part->color.c.b = brightness;
        } else {
            s32 brightness =
                ((phase - 8) * 14) + 0x20;

            target_part->color.c.r = target_part->color.c.g = target_part->color.c.b = brightness;
        }
        if (!(owner_part->flags & SPRITE_OFFSCREEN) &&
            owner_part->frame_index == BELDO_DIM_FIRST_CUE_FRAME && owner_part->frame_ticks == 1) {
            beldo_old_play_sound_if_enabled(AUDIO_BELDO_PART);
        }
    }

    beldo_old_advance_sprite_animation_and_textures(target_part);
    if (owner->flags & NODE_REMOVE) {
        NODE_HEADER(attachment)->flags |= NODE_REMOVE;
        beldo_old_transition_flags[0] |= 0x8000;
    }
}
