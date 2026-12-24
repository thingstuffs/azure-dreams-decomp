#include "shared/vector.h"
#include "dungeon/level/tile_flags.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/audio_commands.h"
#include "shared/entity_height_offsets.h"
#include "common.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "dungeon/level.h"
#include "dungeon/effect/sprite.h"
#include "engine/scene.h"
#include "sdk/libc.h"
#include "dungeon/system.h"
#include "dungeon/effect/travel.h"
#include "dungeon/effect/travel/cycle_seven_color_fade.h"
#include "dungeon/level/movement_limits.h"

extern ObjectNodeHeader *create_random_spin_effect(FacingTravelSpell *, ObjectPosition *);


/* spell.phase of the healing spell. */
enum FacingTravelSpellPhase {
    FACING_TRAVEL_BEGIN = 0, /* set the ticks */
    FACING_TRAVEL_AT_CASTER = 1, /* stay at the caster until it lets the spell go, then aim and create the sprite that flies */
    FACING_TRAVEL_FLY = 2, /* fly to the target */
    FACING_TRAVEL_ARRIVE = 3, /* wait 16 ticks */
    FACING_TRAVEL_HEAL = 4, /* wait 48 ticks, then raise the HP of the target */
    FACING_TRAVEL_WAIT_PARTS = 5, /* wait until no part was updated, then remove */
    FACING_TRAVEL_FLY_ASTRAY = 6, /* without a target, fly ahead */
};

/* Advance an effect toward its target or along its facing direction, then handle its timed states. */
void update_facing_travel_effect(FacingTravelSpell *state, ObjectPosition *motion, register SpriteFrameState *part) {
    ActorRecord *owner;
    ObjectNodeHeader *owner_meta;
    SpriteFrameState *owner_node;
    ObjectPosition *source_motion;
    ObjectPosition *target_pos;
    void *position_or_step;
    s16 *table_x_entry;
    ReachableTileWork work;
    s32 index;
    s32 state_index;
    s32 z_distance;
    s32 next_state;
    u32 color;
    s32 x_distance;
    s16 source_z;
    s16 ground_z;
    u16 tile_x;
    u16 tile_y;
    s16 grid_x;
    s16 grid_y;
    s16 *table_y_entry;
    s32 probe_z;
    s32 dest_x;
    s32 dest_y;
    u16 end_tile_x;
    u16 end_tile_y;
    state_index = state->spell.phase;
    owner = state->spell.caster; state->timer++;

    switch (state_index) {
    case FACING_TRAVEL_BEGIN:
        color = COLOR_NEUTRAL;
        state->timer = 0;
        state->spell.phase++;
        state->direction = FACING_DIRECTION(owner->facing);
        part->color.word = color;

    /* fallthrough */
    case FACING_TRAVEL_AT_CASTER:
        owner_meta = NODE_HEADER(owner);
        owner_node = owner_meta->sprite;
        if (!resolve_record_orientation_or_fallback(owner_node->source, owner_node, &work.offset.orientation, 0)) {
            if (!(owner_meta->sprite->flags & SPRITE_OFFSCREEN)) {
                break;
            }
        }

        position_or_step = owner_meta->position;
        source_motion = position_or_step;
        motion->x.w.i = source_motion->x.w.i;
        motion->y.w.i = source_motion->y.w.i;
        source_z = source_motion->z.w.i;
        motion->z.w.i = source_z;

        if (!(owner_meta->sprite->flags & SPRITE_OFFSCREEN)) {
            motion->x.w.i += work.offset.orientation.vx;
            motion->y.w.i += work.offset.orientation.vy;
            motion->z.w.i += work.offset.orientation.vz;
        } else {
            motion->z.w.i = source_z - 0x40;
        }
        if (!(*state->spell.context & 0x80)) {
            break;
        }

        index = 1;
        if (owner->target != 0) {
            s32 y_delta;

            state->target = owner->target;
            target_pos = NODE_HEADER(owner->target)->position;

            x_distance = target_pos->x.w.i - motion->x.w.i;
            x_distance = abs(x_distance);
            work.offset.orientation.vx = x_distance;

            y_delta = target_pos->y.w.i;
            y_delta -= motion->y.w.i;
            y_delta = abs(y_delta);
            work.offset.orientation.vy = y_delta;

            z_distance = target_pos->z.w.i -
                    entity_height_offsets[state->target->species] - motion->z.w.i;
            z_distance = abs(z_distance);
            work.offset.orientation.vz = z_distance;

            state->duration = x_distance;
            for (; index < 3; index++) {
                if ((s16)work.offset.distance[index] > state->duration) {
                    state->duration = work.offset.distance[index];
                }
            }
            state->duration = state->duration >> 4;
            if (state->duration == 0) {
                state->duration = 1;
            }

            motion->velocity_x.v = (target_pos->x.v - motion->x.v) / state->duration;
            motion->velocity_y.v = (target_pos->y.v - motion->y.v) / state->duration;
            motion->velocity_z.v = (target_pos->z.v -
                          (((entity_height_offsets[state->target->species] >> 1) * 3) << 16) -
                          motion->z.v) / state->duration;
            create_random_spin_effect(state, motion);
            next_state = (u16)state->spell.phase + 1;
        } else {
            SpriteFrameState *tile_node;

            index = 0;
            tile_node = owner_meta->sprite;
            tile_x = tile_node->tile_x;
            tile_y = tile_node->tile_y;
            end_tile_x = tile_x;
            end_tile_y = tile_y;

            while (index < 8) {
                grid_x = tile_x;
                grid_y = tile_y;
                if (check_layer_offset_height(tile_origin(grid_x), tile_origin(grid_y),
                                       owner->ground_height,
                                       state->direction << 9) != 0) {
                    break;
                }
                position_or_step = &dir_step_x[state->direction];
                table_x_entry = position_or_step;
                probe_z = (u16)owner->ground_height;
                probe_z -= 0x20;
                probe_z <<= 16;
                probe_z >>= 16;
                table_y_entry = &dir_step_y[state->direction];
                ground_z = sample_terrain_surface_height(tile_center(grid_x + *table_x_entry),
                    tile_center(grid_y + *table_y_entry),
                    probe_z);
                if (ground_z > TERRAIN_NO_FLOOR || (s16)(ground_z - owner->ground_height) < -0x3F) {
                    break;
                }
                index++;
                tile_x += dir_step_x[state->direction];
                tile_y += dir_step_y[state->direction];
                end_tile_y = tile_y;
                end_tile_x = tile_x;
            }

            target_pos = &work.destination;
            index = 1;
            dest_x = ((end_tile_x << 16) >> 10) + ((dir_step_x[state->direction] + 1) << 5);
            target_pos->x.w.i = dest_x;
            dest_y = ((end_tile_y << 16) >> 10) + ((dir_step_y[state->direction] + 1) << 5);
            target_pos->y.w.i = dest_y;
            target_pos->z.w.i = motion->z.w.i + 0x20;
            work.offset.orientation.vx = abs(target_pos->x.w.i - motion->x.w.i);
            work.offset.orientation.vy = abs(target_pos->y.w.i - motion->y.w.i);
            work.offset.orientation.vz = abs(target_pos->z.w.i - motion->z.w.i);

            state->duration = work.offset.orientation.vx;
            for (; index < 3; index++) {
                if ((s16)work.offset.distance[index] > state->duration) {
                    state->duration = work.offset.distance[index];
                }
            }
            state->duration = state->duration >> 4;
            if (state->duration == 0) {
                state->duration = 1;
            }

            motion->velocity_x.v = (target_pos->x.v - motion->x.v) / state->duration;
            motion->velocity_y.v = (target_pos->y.v - motion->y.v) / state->duration;
            motion->velocity_z.v = (target_pos->z.v - motion->z.v) / state->duration;
            create_owner_tinted_effect(state, motion);
            next_state = FACING_TRAVEL_FLY_ASTRAY;
        }
        state->spell.phase = next_state;
        state->timer = 0;
        break;

    case FACING_TRAVEL_FLY:
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        motion->z.v += motion->velocity_z.v;
        if (state->timer < state->duration) {
            break;
        }
        play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
        state->spell.phase++;
        state->timer = 0;
        break;

    case FACING_TRAVEL_ARRIVE:
        if (state->timer < 0x10) {
            break;
        }
        state->spell.phase++;
        state->timer = 0;
        break;

    case FACING_TRAVEL_HEAL:
        if (state->timer < 0x30) {
            break;
        }
        apply_random_hp_gain(owner->target, state->spell.variant, owner);
        state->spell.phase++;
        state->timer = 0;
        break;

    case FACING_TRAVEL_WAIT_PARTS:
        if (state->active_child_count != 0) {
            break;
        }
        g_dungeon_status.active_actor = 0;
        NODE_MARK_REMOVE(state);
        break;

    case FACING_TRAVEL_FLY_ASTRAY:
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        motion->z.v += motion->velocity_z.v;
        if (state->timer >= state->duration) {
            state->spell.phase = FACING_TRAVEL_WAIT_PARTS;
            state->timer = 0;
        }
        break;

    default:
        break;
    }
    state->active_child_count = 0;
}
