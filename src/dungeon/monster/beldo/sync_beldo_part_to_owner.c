#include "common.h"
#include "shared/sprite_part_command.h"
#include "slus/imports.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/monster/beldo.h"
#include "engine/scene.h"
#include "dungeon/system.h"
#include "shared/audio_commands.h"

/* Keeps Beldo's sprite part at its owner's position plus the average of the current and previous attachment offsets
 * when available. Copies scale and flags and shades parts 1 and 2 by the owner's animation frame. */
void sync_beldo_part_to_owner(AttachedSpriteWithOffsetBody *attachment, ObjectPosition *position_out,
                              SpriteFrameState *part_out) {
    SVECTOR offset;
    SpriteFrameState *source_part;
    ObjectNodeHeader *owner;
    SpritePartCommand *command;
    ObjectPosition *owner_position;
    SpriteFrameState *owner_sprite;
    s8 phase;

    owner = attachment->owner;
    source_part = owner->sprite;
    owner_position = owner->position;

    if (!(source_part->flags & SPRITE_HIDDEN)) {
        part_out->flags &= ~SPRITE_HIDDEN;
    }

    position_out->x.w.i = owner_position->x.w.i;
    position_out->y.w.i = owner_position->y.w.i;
    position_out->z.w.i = owner_position->z.w.i;

    owner_sprite = owner->sprite;
    if (get_sprite_attachment_offset(owner_sprite->source, owner_sprite, &offset,
                                     attachment->offset_id) != NULL) {
        position_out->x.w.i +=
            (offset.vx + attachment->previous_offset_x) / 2;
        position_out->y.w.i +=
            (offset.vy + attachment->previous_offset_y) / 2;
        position_out->z.w.i +=
            (offset.vz + attachment->previous_offset_z) / 2;
        attachment->previous_offset_x = offset.vx;
        attachment->previous_offset_y = offset.vy;
        attachment->previous_offset_z = offset.vz;
    }

    command = part_out->source;
    part_out->scale_x = source_part->scale_x;
    part_out->scale_y = source_part->scale_y;
    part_out->flags = source_part->flags;
    command->code &= ~GPU_CODE_RAW_TEXTURE;

    if (attachment->offset_id == BELDO_PART_BRIGHTEN_FIRST) {
        phase = source_part->frame_index;
        if (phase < 8) {
            s32 brightness = (phase * 14) + 0x20;

            part_out->color.c.r = part_out->color.c.g = part_out->color.c.b = brightness;
        } else {
            s32 brightness = ((15 - phase) * 14) + 0x20;

            part_out->color.c.r = part_out->color.c.g = part_out->color.c.b = brightness;
        }
        if (!(source_part->flags & SPRITE_OFFSCREEN) &&
            source_part->frame_index == BELDO_BRIGHTEN_FIRST_CUE_FRAME && source_part->frame_ticks == 1) {
            play_sound_if_enabled(AUDIO_BELDO_PART);
        }
    }

    if (attachment->offset_id == BELDO_PART_DIM_FIRST) {
        phase = source_part->frame_index;
        if (phase < 8) {
            s32 brightness = ((7 - phase) * 14) + 0x20;

            part_out->color.c.r = part_out->color.c.g = part_out->color.c.b = brightness;
        } else {
            s32 brightness = ((phase - 8) * 14) + 0x20;

            part_out->color.c.r = part_out->color.c.g = part_out->color.c.b = brightness;
        }
        if (!(source_part->flags & SPRITE_OFFSCREEN) &&
            source_part->frame_index == BELDO_DIM_FIRST_CUE_FRAME && source_part->frame_ticks == 1) {
            play_sound_if_enabled(AUDIO_BELDO_PART);
        }
    }

    advance_sprite_animation_and_textures(part_out);
    if (owner->flags & NODE_REMOVE) {
        NODE_MARK_REMOVE(attachment);
    }
}
