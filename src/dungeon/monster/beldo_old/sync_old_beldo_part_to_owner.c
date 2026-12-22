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

/* Copies part state and applies smoothed position offsets and phase-dependent shading. */
void sync_old_beldo_part_to_owner(AttachedSpriteWithOffsetBody *root, ObjectPosition *output_transform, SpriteFrameState *target_part)
{
    SVECTOR offset;
    SpriteFrameState *render_part = target_part;
    ObjectNodeHeader *owner;
    SpriteFrameState *owner_part;
    SpritePartCommand *command;
    ObjectPosition *owner_position;
    SpriteFrameState *motion_part;
    s8 phase;

    owner = root->owner;
    owner_part = owner->sprite;
    owner_position = owner->position;

    if (!(owner_part->flags & 0x80)) {
        render_part->flags &= 0xFF7F;
    }

    output_transform->x.w.i = owner_position->x.w.i;
    output_transform->y.w.i = owner_position->y.w.i;
    output_transform->z.w.i = owner_position->z.w.i;

    motion_part = owner->sprite;
    if (func_8003DA40(motion_part->source, motion_part, &offset,
                      root->offset_id) != 0) {
        output_transform->x.w.i +=
            (offset.vx + root->previous_offset_x) / 2;
        output_transform->y.w.i +=
            (offset.vy + root->previous_offset_y) / 2;
        output_transform->z.w.i +=
            (offset.vz + root->previous_offset_z) / 2;
        root->previous_offset_x = offset.vx;
        root->previous_offset_y = offset.vy;
        root->previous_offset_z = offset.vz;
    }

    command = render_part->source;
    render_part->scale_x = owner_part->scale_x;
    render_part->scale_y = owner_part->scale_y;
    render_part->flags = owner_part->flags;
    command->code &= 0xFE;

    if (root->offset_id == 1) {
        phase = owner_part->frame_index;
        if (phase < 8) {
            s32 brightness =
                (phase * 14) + 0x20;

            render_part->color.c.b = brightness;
            render_part->color.c.g = brightness;
            render_part->color.c.r = brightness;
        } else {
            s32 brightness =
                ((15 - phase) * 14) + 0x20;

            render_part->color.c.b = brightness;
            render_part->color.c.g = brightness;
            render_part->color.c.r = brightness;
        }
        if (!(owner_part->flags & SPRITE_OFFSCREEN) &&
            owner_part->frame_index == 0xC && owner_part->frame_ticks == 1) {
            func_800A4398(0x709);
        }
    }

    if (root->offset_id == 2) {
        phase = owner_part->frame_index;
        if (phase < 8) {
            s32 brightness =
                ((7 - phase) * 14) + 0x20;

            render_part->color.c.b = brightness;
            render_part->color.c.g = brightness;
            render_part->color.c.r = brightness;
        } else {
            s32 brightness =
                ((phase - 8) * 14) + 0x20;

            render_part->color.c.b = brightness;
            render_part->color.c.g = brightness;
            render_part->color.c.r = brightness;
        }
        if (!(owner_part->flags & SPRITE_OFFSCREEN) &&
            owner_part->frame_index == 0x4 && owner_part->frame_ticks == 1) {
            func_800A4398(0x709);
        }
    }

    func_80047454(render_part);
    if (owner->flags & NODE_REMOVE) {
        NODE_HEADER(root)->flags |= NODE_REMOVE;
        beldo_old_transition_flags[0] |= 0x8000;
    }
}

