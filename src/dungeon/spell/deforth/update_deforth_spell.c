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
#include "dungeon/spell/deaforth.h"
#include "dungeon/level/movement_limits.h"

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

#define SET_DEFORTH_DURATION(spell, offset, axis) \
    { \
        (spell)->duration = (offset).vx; \
        for ((axis) = 1; (axis) < 3; (axis)++) { \
            if ((&(offset).vx)[axis] > (spell)->duration) { \
                (spell)->duration = (&(offset).vx)[axis]; \
            } \
        } \
        (spell)->duration >>= 4; \
        if ((spell)->duration == 0) { \
            (spell)->duration = 1; \
        } \
    }

/* Advance an effect toward its target or along its facing direction, then handle its timed states. */
void update_deforth_spell(FacingTravelSpell *travel, ObjectPosition *motion, register SpriteFrameState *spell_sprite) {
    ActorRecord *owner;
    ObjectNodeHeader *owner_meta;
    SpriteFrameState *owner_sprite;
    ObjectPosition *source_motion;
    ObjectPosition *target_pos;
    ReachableTileWork work;
    s32 index;
    s32 state_index;
    s32 z_distance;
    s32 next_state;
    s32 x_distance;
    s16 source_z;
    s16 ground_z;
    u16 tile_x;
    u16 tile_y;
    s16 grid_x;
    s16 grid_y;
    s32 dest_x;
    s32 dest_y;
    u16 end_tile_x;
    u16 end_tile_y;
    state_index = travel->spell.phase;
    owner = travel->spell.caster;
    travel->timer++;

    switch (state_index) {
    case FACING_TRAVEL_BEGIN:
        travel->timer = 0;
        travel->spell.phase++;
        travel->direction = FACING_DIRECTION(owner->creature.facing);
        spell_sprite->color.word = COLOR_NEUTRAL;

    /* fallthrough */
    case FACING_TRAVEL_AT_CASTER:
        owner_meta = NODE_HEADER(owner);
        owner_sprite = owner_meta->sprite;
        if (!get_sprite_attachment_offset(owner_sprite->source, owner_sprite, &work.offset, 0)) {
            if (!(owner_meta->sprite->flags & SPRITE_OFFSCREEN)) {
                break;
            }
        }

        source_motion = owner_meta->position;
        motion->x.w.i = source_motion->x.w.i;
        motion->y.w.i = source_motion->y.w.i;
        source_z = source_motion->z.w.i;
        motion->z.w.i = source_z;

        if (!(owner_meta->sprite->flags & SPRITE_OFFSCREEN)) {
            motion->x.w.i += work.offset.vx;
            motion->y.w.i += work.offset.vy;
            motion->z.w.i += work.offset.vz;
        } else {
            motion->z.w.i = source_z - 64;
        }
        if (!(*travel->spell.context & ACTION_SPELL_RELEASED)) {
            break;
        }

        if (owner->creature.target != NULL) {
            s32 y_delta;

            travel->target = owner->creature.target;
            target_pos = NODE_HEADER(owner->creature.target)->position;

            x_distance = target_pos->x.w.i - motion->x.w.i;
            x_distance = abs(x_distance);
            work.offset.vx = x_distance;

            y_delta = target_pos->y.w.i;
            y_delta -= motion->y.w.i;
            y_delta = abs(y_delta);
            work.offset.vy = y_delta;

            z_distance = target_pos->z.w.i -
                         entity_height_offsets[travel->target->creature.species] - motion->z.w.i;
            z_distance = abs(z_distance);
            work.offset.vz = z_distance;

            SET_DEFORTH_DURATION(travel, work.offset, index);

            motion->velocity_x.v = (target_pos->x.v - motion->x.v) / travel->duration;
            motion->velocity_y.v = (target_pos->y.v - motion->y.v) / travel->duration;
            motion->velocity_z.v =
                (target_pos->z.v - (((entity_height_offsets[travel->target->creature.species] >> 1) * 3) << 16) -
                 motion->z.v) /
                travel->duration;
            create_random_spin_effect(travel, motion);
            next_state = (u16)travel->spell.phase + 1;
        } else {
            SpriteFrameState *tile_sprite;

            index = 0;
            tile_sprite = owner_meta->sprite;
            tile_x = tile_sprite->tile_x;
            tile_y = tile_sprite->tile_y;
            end_tile_x = tile_x;
            end_tile_y = tile_y;

            while (index < SPELL_ASTRAY_TILE_LIMIT) {
                grid_x = tile_x;
                grid_y = tile_y;
                if (is_next_tile_blocked_or_without_floor(tile_origin(grid_x), tile_origin(grid_y),
                                                          owner->creature.ground_height,
                                                          travel->direction << DIRECTION_SHIFT) != 0) {
                    break;
                }
                ground_z = sample_terrain_surface_height(tile_center(grid_x + dir_step_x[travel->direction]),
                                                         tile_center(grid_y + dir_step_y[travel->direction]),
                                                         owner->creature.ground_height - HEIGHT_STEP);
                if (ground_z > TERRAIN_NO_FLOOR || (s16)(ground_z - owner->creature.ground_height) <
                                                       -SPELL_ASTRAY_MAX_RISE) {
                    break;
                }
                index++;
                tile_x += dir_step_x[travel->direction];
                tile_y += dir_step_y[travel->direction];
                end_tile_y = tile_y;
                end_tile_x = tile_x;
            }

            target_pos = &work.destination;
            dest_x = ((end_tile_x << 16) >> 10) + ((dir_step_x[travel->direction] + 1) << 5);
            target_pos->x.w.i = dest_x;
            dest_y = ((end_tile_y << 16) >> 10) + ((dir_step_y[travel->direction] + 1) << 5);
            target_pos->y.w.i = dest_y;
            target_pos->z.w.i = motion->z.w.i + 32;
            work.offset.vx = abs(target_pos->x.w.i - motion->x.w.i);
            work.offset.vy = abs(target_pos->y.w.i - motion->y.w.i);
            work.offset.vz = abs(target_pos->z.w.i - motion->z.w.i);

            SET_DEFORTH_DURATION(travel, work.offset, index);

            motion->velocity_x.v = (target_pos->x.v - motion->x.v) / travel->duration;
            motion->velocity_y.v = (target_pos->y.v - motion->y.v) / travel->duration;
            motion->velocity_z.v = (target_pos->z.v - motion->z.v) / travel->duration;
            create_timed_spinning_sprite(travel, motion);
            next_state = FACING_TRAVEL_FLY_ASTRAY;
        }
        travel->spell.phase = next_state;
        travel->timer = 0;
        break;

    case FACING_TRAVEL_FLY:
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        motion->z.v += motion->velocity_z.v;
        if (travel->timer < travel->duration) {
            break;
        }
        play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
        travel->spell.phase++;
        travel->timer = 0;
        break;

    case FACING_TRAVEL_ARRIVE:
        if (travel->timer < 16) {
            break;
        }
        travel->spell.phase++;
        travel->timer = 0;
        break;

    case FACING_TRAVEL_HEAL:
        if (travel->timer < 48) {
            break;
        }
        add_hp_delta_and_show_popup(owner->creature.target, travel->spell.variant, owner);
        travel->spell.phase++;
        travel->timer = 0;
        break;

    case FACING_TRAVEL_WAIT_PARTS:
        if (travel->child_updates != 0) {
            break;
        }
        g_dungeon_status.active_actor = NULL;
        NODE_MARK_REMOVE(travel);
        break;

    case FACING_TRAVEL_FLY_ASTRAY:
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        motion->z.v += motion->velocity_z.v;
        if (travel->timer >= travel->duration) {
            travel->spell.phase = FACING_TRAVEL_WAIT_PARTS;
            travel->timer = 0;
        }
        break;

    default:
        break;
    }
    travel->child_updates = 0;
}
