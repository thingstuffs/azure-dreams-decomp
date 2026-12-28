#include "shared/vector.h"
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
#include "dungeon/effect/travel.h"
#include "dungeon/level/movement_limits.h"
#include "shared/direction.h"



/* spell.phase of the spell that gives its target HP. */
enum HealSpellPhase {
    HEAL_SPELL_BEGIN = 0, /* set colour and direction */
    HEAL_SPELL_AT_CASTER = 1, /* stay at the caster until it lets the spell go, then aim and create the sprite that flies */
    HEAL_SPELL_FLY = 2, /* fly to the target */
    HEAL_SPELL_ARRIVE = 3, /* wait twelve ticks, then create the copy */
    HEAL_SPELL_HEAL = 4, /* wait 49 ticks, then give HP */
    HEAL_SPELL_WAIT_PARTS = 5, /* wait until no part is left, then remove */
    HEAL_SPELL_FLY_ASTRAY = 6, /* without a target, fly up to eight tiles ahead */
};

/* Updates an owner-directed movement sequence and its timed action states. */
void update_deoforth_spell(DirectedMovementSpell *action, ObjectPosition *motion, SpriteFrameState *aux_sprite)
{
    ObjectNodeHeader *owner_node;
    ActorRecord *owner;
    s32 dispatch_state;
    s32 index;
    s32 next_state;
    ObjectPosition destination;
    SVECTOR offset;
    /* Position and direction entries occupy this register at different times. */
    void *binding;
    ObjectPosition *position;
    s16 *step_x;
    u16 position_z;
    dispatch_state = action->spell.phase;
    owner = action->spell.caster;
    action->timer++;
    switch (dispatch_state) {
    case HEAL_SPELL_BEGIN:
        action->timer = 0;
        action->spell.phase++;
        action->direction = FACING_DIRECTION(owner->creature.facing);
        aux_sprite->color.word = COLOR_NEUTRAL;

    /* fallthrough */
    case HEAL_SPELL_AT_CASTER:
        owner_node = NODE_HEADER(owner);
        if (get_sprite_attachment_offset(owner_node->sprite->source, owner_node->sprite, &offset, 0) == 0 &&
            !(owner_node->sprite->flags & SPRITE_OFFSCREEN)) {
            break;
        }

        binding = owner_node->position;
        position = binding;
        motion->x.w.i = position->x.w.i;
        motion->y.w.i = position->y.w.i;
        position_z = position->z.w.i;
        motion->z.w.i = position_z;

        if (!(owner_node->sprite->flags & SPRITE_OFFSCREEN)) {
            s16 adjusted_z;
            motion->x.w.i += offset.vx;
            motion->y.w.i += offset.vy;
            adjusted_z = motion->z.w.i;
            adjusted_z += offset.vz;
            motion->z.w.i = adjusted_z;
        } else {
            motion->z.w.i = position_z - 64;
        }

        if (*action->spell.context & ACTION_SPELL_RELEASED) {
            ObjectPosition *target;
            if (owner->creature.target != 0) {
                s32 x_delta;


                target = NODE_HEADER(owner->creature.target)->position;
                offset.vx = x_delta = abs(target->x.w.i - motion->x.w.i);
                offset.vy = abs(target->y.w.i - motion->y.w.i);
                offset.vz = abs(owner->creature.target->creature.ground_height - motion->z.w.i);

                action->duration = x_delta;
                for (index = 1; index < 3; index++) {
                    if ((&offset.vx)[index] > action->duration) {
                        action->duration = (&offset.vx)[index];
                    }
                }
                action->duration = action->duration >> 4;
                if (action->duration == 0) {
                    action->duration = 1;
                }

                motion->velocity_x.v = (target->x.v - motion->x.v) / action->duration;
                motion->velocity_y.v = (target->y.v - motion->y.v) / action->duration;
                motion->velocity_z.v =
                    ((owner->creature.target->creature.ground_height << 16) - motion->z.v) /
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
                s16 floor_height;
                s32 dest_x;
                s32 dest_y;

                index = 0;
                path_x = owner_node->sprite->tile_x;
                path_y = owner_node->sprite->tile_y;
                last_x = path_x;
                saved_y = path_y;
                while (index < 8) {
                    grid_x = path_x;
                    grid_y = path_y;
                    if (is_next_tile_blocked_or_without_floor(tile_origin(grid_x), tile_origin(grid_y), owner->creature.ground_height,
                            action->direction << DIRECTION_SHIFT) != 0) {
                        break;
                    }
                    binding = &dir_step_x[action->direction];
                    step_x = binding;
                    probe_z = (u16)owner->creature.ground_height;
                    probe_z -= 32;
                    probe_z <<= 16;
                    probe_z >>= 16;
                    floor_height = sample_terrain_surface_height(tile_center(grid_x + *step_x),
                        tile_center(grid_y + *(&dir_step_y[action->direction])), probe_z);
                    if (floor_height > TERRAIN_NO_FLOOR || (s16)(floor_height - owner->creature.ground_height) < -63) {
                        break;
                    }
                    index++;
                    path_x += dir_step_x[action->direction];
                    path_y += dir_step_y[action->direction];
                    saved_y = path_y;
                    last_x = path_x;
                }

                target = &destination;
                dest_x = ((last_x << 16) >> 10) + ((dir_step_x[action->direction] + 1) << 5);
                target->x.w.i = dest_x;
                dest_y = ((saved_y << 16) >> 10) + ((dir_step_y[action->direction] + 1) << 5);
                target->y.w.i = dest_y;
                target->z.w.i = motion->z.w.i + 32;
                offset.vx = abs(target->x.w.i - motion->x.w.i);
                offset.vy = abs(target->y.w.i - motion->y.w.i);
                offset.vz = abs(target->z.w.i - motion->z.w.i);

                action->duration = offset.vx;
                for (index = 1; index < 3; index++) {
                    if ((&offset.vx)[index] > action->duration) {
                        action->duration = (&offset.vx)[index];
                    }
                }
                action->duration = action->duration >> 4;
                if (action->duration == 0) {
                    action->duration = 1;
                }

                motion->velocity_x.v = (target->x.v - motion->x.v) / action->duration;
                motion->velocity_y.v = (target->y.v - motion->y.v) / action->duration;
                motion->velocity_z.v = (target->z.v - motion->z.v) / action->duration;
                create_scaled_rotation_effect(action, motion);
                next_state = HEAL_SPELL_FLY_ASTRAY;
            }
            action->spell.phase = next_state;
            action->timer = 0;
        }
        break;

    case HEAL_SPELL_FLY:
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        motion->z.v += motion->velocity_z.v;
        if (action->timer >= action->duration) {
            play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
            action->timer = 0;
            action->spell.phase++;
        }
        break;

    case HEAL_SPELL_ARRIVE:
        if (action->timer >= 12) {
            create_motion_copy_sprite(action, motion);
            action->timer = 0;
            action->spell.phase++;
        }
        break;

    case HEAL_SPELL_HEAL:
        if (action->timer >= 49) {
            apply_large_random_wind_hp_gain(owner->creature.target, action->spell.variant, owner);
            action->timer = 0;
            action->spell.phase++;
        }
        break;

    case HEAL_SPELL_WAIT_PARTS:
        if (action->child_updates == 0) {
            g_dungeon_status.active_actor = 0;
            NODE_MARK_REMOVE(action);
        }
        break;

    case HEAL_SPELL_FLY_ASTRAY:
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        motion->z.v += motion->velocity_z.v;
        if (action->timer >= action->duration) {
            action->spell.phase = HEAL_SPELL_WAIT_PARTS;
            action->timer = 0;
        }
    }
    action->child_updates = 0;
}

