#include "dungeon/level/tile_flags.h"
#include "shared/audio_commands.h"
#include "common.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "dungeon/level.h"
#include "engine/scene.h"
#include "dungeon/effect/shade.h"
#include "sdk/libc.h"
#include "dungeon/system.h"


typedef struct Owner {
    u8 pad0[0x2A];
    u16 flags;
    u8 pad2C[0x34];
    void *target;
    u8 pad64[0x24];
    s16 z;
} Owner;

typedef struct LargeInt {
    s32 value;
    s32 pad[2];
} LargeInt;



extern void interpolate_view_parameters(void *, u8, Owner *);


/* Updates an owner-directed movement sequence and its timed action states. */
void update_directed_movement_sequence(DirectedMovementSpell *action, ObjectPosition *motion, SpriteFrameState *aux_sprite)
{
    ObjectNodeHeader *owner_node;
    Owner *owner;
    s32 dispatch_state;
    s32 index;
    s32 next_state;
    DirectedMovementWork stack;
    ObjectPosition *position;
    u16 position_z;
    dispatch_state = action->spell.phase;
    owner = (Owner *)action->spell.caster;
    action->timer++;
    switch (dispatch_state) {
    case 0:
        action->timer = 0;
        action->spell.phase++;
        action->direction = (owner->flags >> 9) & 7;
        aux_sprite->color.word = 0x00808080;

    case 1:
        owner_node = NODE_HEADER(owner);
        if (resolve_record_orientation_or_fallback(owner_node->sprite->source, owner_node->sprite, stack.diffs, 0) == 0 &&
            !(owner_node->sprite->flags & 0x8000)) {
            break;
        }

        position = owner_node->position;
        motion->x.w.i = position->x.w.i;
        motion->y.w.i = position->y.w.i;
        position_z = position->z.w.i;
        motion->z.w.i = position_z;

        if (!(owner_node->sprite->flags & 0x8000)) {
            s16 adjusted_z;
            motion->x.w.i += stack.diffs[0];
            motion->y.w.i += stack.diffs[1];
            adjusted_z = (u16)motion->z.w.i;
            adjusted_z += (u16)stack.diffs[2];
            motion->z.w.i = adjusted_z;
        } else {
            motion->z.w.i = position_z - 64;
        }

        if (*action->spell.context & 0x80) {
            ObjectPosition *target;
            if (owner->target != 0) {
                s32 x_delta;
                u8 *delta_iter;

                index = 1;

                target = NODE_HEADER(owner->target)->position;
                stack.diffs[0] = x_delta = abs(target->x.w.i - motion->x.w.i);
                stack.diffs[1] = abs(target->y.w.i - motion->y.w.i);
                stack.diffs[2] = abs(*(s16 *)((u8 *)owner->target + 0x88) - motion->z.w.i);

                action->duration = x_delta;
                do {
                    s32 signed_delta;
                    u32 delta_bits;

                    delta_iter = (u8 *)&stack.local + index * 2;
                    signed_delta = *(s16 *)(delta_iter + 24);
                    delta_bits = *(u16 *)(delta_iter + 24);
                    if (signed_delta > action->duration) {
                        action->duration = delta_bits;
                    }
                    index++;
                } while (index < 3);
                action->duration = action->duration >> 4;
                if (action->duration == 0) {
                    action->duration = 1;
                }

                motion->velocity_x.v = (target->x.v - motion->x.v) / action->duration;
                motion->velocity_y.v = (target->y.v - motion->y.v) / action->duration;
                motion->velocity_z.v =
                    ((*(s16 *)((u8 *)owner->target + 0x88) << 16) - motion->z.v) /
                    action->duration;
                create_random_variant_effect(action, motion);
                next_state = (u16)action->spell.phase + 1;
            } else {
                u16 path_x;
                u16 path_y;
                s16 grid_x;
                s16 grid_y;
                u16 last_x;
                u16 saved_y;
                s32 probe_z;
                s16 *step_y;
                s32 floor_height;
                s32 dest_x;
                s32 dest_y;

                index = 0;
                path_x = owner_node->sprite->tile_x;
                path_y = owner_node->sprite->tile_y;
                last_x = path_x;
                saved_y = path_y;
                while (index < 8) {
                    grid_x = (s16)path_x;
                    grid_y = (s16)path_y;
                    if ((s16)check_layer_offset_height((grid_x << 6) & 0xFFC0, (grid_y << 6) & 0xFFC0, owner->z,
                            (s16)(action->direction << 9)) != 0) {
                        break;
                    }
                    position = (ObjectPosition *)&dir_step_x[action->direction];
                    probe_z = (u16)owner->z;
                    probe_z -= 32;
                    probe_z = (u32)probe_z << 16;
                    probe_z >>= 16;
                    step_y = &dir_step_y[action->direction];
                    floor_height = sample_terrain_surface_height(((grid_x + *(s16 *)position) << 6) + 32 & 0xFFE0,
                        ((grid_y + *step_y) << 6) + 32 & 0xFFE0, probe_z);
                    if ((s16)floor_height >= 513 || (s16)(floor_height - owner->z) < -63) {
                        break;
                    }
                    index++;
                    path_x += dir_step_x[action->direction];
                    path_y += dir_step_y[action->direction];
                    saved_y = path_y;
                    last_x = path_x;
                }

                target = &stack.local;
                index = 1;
                dest_x = ((last_x << 16) >> 10) + ((dir_step_x[action->direction] + 1) << 5);
                target->x.w.i = dest_x;
                dest_y = ((saved_y << 16) >> 10) + ((dir_step_y[action->direction] + 1) << 5);
                target->y.w.i = dest_y;
                target->z.w.i = motion->z.w.i + 32;
                stack.diffs[0] = abs(target->x.w.i - motion->x.w.i);
                stack.diffs[1] = abs(target->y.w.i - motion->y.w.i);
                stack.diffs[2] = abs(target->z.w.i - motion->z.w.i);

                action->duration = stack.diffs[0];
                do {
                    s32 signed_delta;
                    u32 delta_bits;
                    u8 *delta_iter;

                    delta_iter = (u8 *)&stack.local + index * 2;
                    signed_delta = *(s16 *)(delta_iter + 24);
                    delta_bits = *(u16 *)(delta_iter + 24);
                    if (signed_delta > action->duration) {
                        action->duration = delta_bits;
                    }
                    index++;
                } while (index < 3);
                action->duration = action->duration >> 4;
                if (action->duration == 0) {
                    action->duration = 1;
                }

                motion->velocity_x.v = (target->x.v - motion->x.v) / action->duration;
                motion->velocity_y.v = (target->y.v - motion->y.v) / action->duration;
                motion->velocity_z.v = (target->z.v - motion->z.v) / action->duration;
                create_scaled_rotation_effect(action, motion);
                next_state = 6;
            }
            action->spell.phase = next_state;
            action->timer = 0;
        }
        break;

    case 2:
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        motion->z.v += motion->velocity_z.v;
        if (action->timer >= action->duration) {
            play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
            action->timer = 0;
            action->spell.phase++;
        }
        break;

    case 3:
        if (action->timer >= 12) {
            create_motion_copy_sprite(action, motion);
            action->timer = 0;
            action->spell.phase++;
        }
        break;

    case 4:
        if (action->timer >= 49) {
            interpolate_view_parameters(owner->target, action->spell.variant, owner);
            action->timer = 0;
            action->spell.phase++;
        }
        break;

    case 5:
        if (action->active_child_count == 0) {
            g_dungeon_status.active_actor = 0;
            NODE_HEADER(action)->flags |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }
        break;

    case 6:
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        motion->z.v += motion->velocity_z.v;
        if (action->timer >= action->duration) {
            action->spell.phase = 5;
            action->timer = 0;
        }
    }
    action->active_child_count = 0;
}

