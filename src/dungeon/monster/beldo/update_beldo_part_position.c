#include "shared/actor_status_flags.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_ids.h"
#include "common.h"
#include "shared/sprite_part_command.h"
#include "slus/imports.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/monster/beldo.h"
#include "engine/scene.h"
#include "shared/object_node.h"
#include "dungeon/system.h"

/* Keeps a part on Beldo's attachment point, its offset averaged with that of the last tick, and pulses its
 * brightness; parts 1 and 2 pulse in opposite phase, each with its sound. */
void sync_beldo_part_to_owner_copy_c(AttachedSpriteWithOffsetBody *root_data, ObjectPosition *position_data, SpriteFrameState *sprite)
{
    SVECTOR motion_offset;
    SpriteFrameState *render_part = sprite;
    SpriteFrameState *owner_sprite;
    ObjectNodeHeader *owner;
    SpritePartCommand *command;
    ObjectPosition *owner_position;
    SpriteFrameState *motion_part;
    s8 phase;

    owner = root_data->owner;
    owner_sprite = owner->sprite;
    owner_position = owner->position;

    if (!(owner_sprite->flags & SPRITE_HIDDEN)) {
        render_part->flags &= ~SPRITE_HIDDEN;
    }

    position_data->x.w.i = owner_position->x.w.i;
    position_data->y.w.i = owner_position->y.w.i;
    position_data->z.w.i = owner_position->z.w.i;

    motion_part = owner->sprite;
    if (get_sprite_attachment_offset(motion_part->source, motion_part, &motion_offset,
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

    command = render_part->source;
    render_part->scale_x = owner_sprite->scale_x;
    render_part->scale_y = owner_sprite->scale_y;
    render_part->flags = owner_sprite->flags;
    command->code &= ~GPU_CODE_RAW_TEXTURE;

    if (root_data->offset_id == 1) {
        s32 intensity;

        phase = owner_sprite->frame_index;

        if (phase < 8) {
            intensity = (phase * 14) + 0x20;
        } else {
            intensity = ((15 - phase) * 14) + 0x20;
        }
        render_part->color.c.b = intensity;
        render_part->color.c.g = intensity;
        render_part->color.c.r = intensity;
        if (!(owner_sprite->flags & SPRITE_OFFSCREEN) &&
            owner_sprite->frame_index == 0xC && owner_sprite->frame_ticks == 1) {
            play_sound_if_enabled(0x709);
        }
    }

    if (root_data->offset_id == 2) {
        s32 intensity;

        phase = owner_sprite->frame_index;

        if (phase < 8) {
            intensity = ((7 - phase) * 14) + 0x20;
        } else {
            intensity = ((phase - 8) * 14) + 0x20;
        }
        render_part->color.c.b = intensity;
        render_part->color.c.g = intensity;
        render_part->color.c.r = intensity;
        if (!(owner_sprite->flags & SPRITE_OFFSCREEN) &&
            owner_sprite->frame_index == 0x4 && owner_sprite->frame_ticks == 1) {
            play_sound_if_enabled(0x709);
        }
    }

    advance_sprite_animation_and_textures(render_part);
    if (owner->flags & NODE_REMOVE) {
        NODE_MARK_REMOVE(root_data);
    }
}

