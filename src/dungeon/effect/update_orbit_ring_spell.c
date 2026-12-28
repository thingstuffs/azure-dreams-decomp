#include "common.h"
#include "shared/vector.h"
#include "dungeon/effect.h"
#include "dungeon/effect/orbit_ring_spell.h"
#include "dungeon/effect/sprite/create_coordinate_sprite_effect.h"
#include "dungeon/level.h"
#include "dungeon/level/tile_flags.h"
#include "dungeon/system.h"
#include "engine/scene.h"
#include "sdk/abs.h"
#include "shared/dir_step.h"
#include "shared/dungeon_status.h"
#include "shared/entity_height_offsets.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/object_node_flags.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/level/movement_limits.h"
#include "shared/audio_commands.h"
#include "shared/direction.h"

/* SpellEffectHeader.phase of update_deaheal_spell. */
enum OrbitRingPhase {
    ORBIT_RING_BEGIN = 0,
    ORBIT_RING_AT_CASTER = 1, /* stay at the caster until it lets the spell go, then aim */
    ORBIT_RING_FLY = 2, /* to the target, then create the ring and the ten sprites */
    ORBIT_RING_GROW = 3, /* the ring grows and brightens for 32 ticks */
    ORBIT_RING_HOLD = 4, /* 32 ticks */
    ORBIT_RING_SHRINK = 5, /* 32 ticks, then raise a value of the target */
    ORBIT_RING_WAIT_PARTS = 6, /* wait until no part is left, then remove */
    ORBIT_RING_FLY_ASTRAY = 7, /* without a target, fly ahead */
};

void update_deaheal_spell(OrbitRingSpell *spell, ObjectPosition *motion, SpriteFrameState *sprite) {
    ActorRecord *caster = spell->effect.caster;
    ObjectPosition destination;
    SVECTOR delta;
    ObjectNodeHeader *caster_node;
    ObjectPosition *target_position;
    int i;
    ObjectPosition *caster_position;
    u16 tile_x, tile_y;
    u16 end_tile_x, end_tile_y;
    s16 grid_x, grid_y;
    s16 height;
    int end_x, end_y;

    spell->timer++;
    spell->spin = (spell->spin + 64) % 4096;
    spell->orbit = (spell->orbit + 128) % 4096;
    switch (spell->effect.phase) {
    case ORBIT_RING_BEGIN:
        spell->timer = 0;
        spell->effect.phase++;
        spell->direction = FACING_DIRECTION(caster->creature.facing);
        spell->ring = 0;
        for (i = 0; i < 10; i++) {
            spell->orbs[i] = 0;
        }
        sprite->color.word = COLOR_NEUTRAL;
        /* fall through */
    case ORBIT_RING_AT_CASTER:
        caster_node = NODE_HEADER(caster);
        if (!get_sprite_attachment_offset(caster_node->sprite->source, caster_node->sprite, &delta, 0) &&
            !(caster_node->sprite->flags & SPRITE_OFFSCREEN)) {
            break;
        }
        caster_position = caster_node->position;

        motion->x.w.i = caster_position->x.w.i;
        motion->y.w.i = caster_position->y.w.i;
        motion->z.w.i = caster_position->z.w.i;
        if (!(caster_node->sprite->flags & SPRITE_OFFSCREEN)) {
            motion->x.w.i += delta.vx;
            motion->y.w.i += delta.vy;
            motion->z.w.i += delta.vz;
        } else {
            motion->z.w.i -= 64;
        }
        if (!(*spell->effect.context & ACTION_SPELL_RELEASED)) {
            break;
        }
        if (caster->creature.target) {
            target_position = NODE_HEADER(caster->creature.target)->position;
            delta.vx = abs(target_position->x.w.i - motion->x.w.i);
            delta.vy = abs(target_position->y.w.i - motion->y.w.i);
            delta.vz = abs(target_position->z.w.i - (entity_height_offsets[caster->creature.target->creature.species] >> 1) - motion->z.w.i);
            spell->duration = delta.vx;
            for (i = 1; i < 3; i++) {
                if ((&delta.vx)[i] > spell->duration) {
                    spell->duration = (&delta.vx)[i];
                }
            }
            spell->duration >>= 4;
            if (spell->duration == 0) {
                spell->duration = 1;
            }
            motion->velocity_x.w.i = (target_position->x.w.i - motion->x.w.i) / spell->duration;
            motion->velocity_y.w.i = (target_position->y.w.i - motion->y.w.i) / spell->duration;
            motion->velocity_z.w.i = (target_position->z.w.i - (entity_height_offsets[caster->creature.target->creature.species] >> 1) -
                                  motion->z.w.i) / spell->duration;
            spell->effect.phase++;
        } else {
            i = 0;
            tile_x = caster_node->sprite->tile_x;
            tile_y = caster_node->sprite->tile_y;
            end_tile_x = tile_x;
            end_tile_y = tile_y;
            while (i < 8) { /* it flies eight tiles at most */
                grid_x = tile_x;
                grid_y = tile_y;
                if (is_next_tile_blocked_or_without_floor(tile_origin(grid_x), tile_origin(grid_y), caster->creature.ground_height,
                                                   spell->direction << DIRECTION_SHIFT)) {
                    break;
                }
                height = sample_terrain_surface_height(tile_center(grid_x + dir_step_x[spell->direction]),
                    tile_center(grid_y + dir_step_y[spell->direction]),
                                                       caster->creature.ground_height - HEIGHT_STEP);
                if (height > TERRAIN_NO_FLOOR || (s16)(height - caster->creature.ground_height) < -63) {
                    break;
                }
                i++;
                tile_x += dir_step_x[spell->direction];
                tile_y += dir_step_y[spell->direction];
                end_tile_y = tile_y;
                end_tile_x = tile_x;
            }
            target_position = &destination;
            end_x = ((end_tile_x << 16) >> 10) + ((dir_step_x[spell->direction] + 1) << 5);
            target_position->x.w.i = end_x;
            end_y = ((end_tile_y << 16) >> 10) + ((dir_step_y[spell->direction] + 1) << 5);
            target_position->y.w.i = end_y;
            target_position->z.w.i = motion->z.w.i;
            delta.vx = abs(target_position->x.w.i - motion->x.w.i);
            delta.vy = abs(target_position->y.w.i - motion->y.w.i);
            delta.vz = abs(target_position->z.w.i - motion->z.w.i);
            spell->duration = delta.vx;
            for (i = 1; i < 3; i++) {
                if ((&delta.vx)[i] > spell->duration) {
                    spell->duration = (&delta.vx)[i];
                }
            }
            spell->duration >>= 4;
            if (spell->duration == 0) {
                spell->duration = 1;
            }
            motion->velocity_x.v = (target_position->x.v - motion->x.v) / spell->duration;
            motion->velocity_y.v = (target_position->y.v - motion->y.v) / spell->duration;
            motion->velocity_z.v = (target_position->z.v - motion->z.v) / spell->duration;
            spell->effect.phase = ORBIT_RING_FLY_ASTRAY;
        }
        spell->trail = create_randomly_rotated_sprite(spell, motion);
        spell->timer = 0;
        break;
    case ORBIT_RING_FLY:
        motion->x.w.i += motion->velocity_x.w.i;
        motion->y.w.i += motion->velocity_y.w.i;
        motion->z.w.i += motion->velocity_z.w.i;
        if (spell->trail) {
            *spell->trail->position = *motion;
        }
        if (spell->timer >= spell->duration) {
            spell->timer = 0;
            spell->spin = 0;
            spell->orbit = 0x800;
            spell->effect.phase++;
            target_position = NODE_HEADER(caster->creature.target)->position;
            motion->x.w.i = target_position->x.w.i;
            motion->y.w.i = target_position->y.w.i;
            motion->z.w.i = target_position->z.w.i - (entity_height_offsets[caster->creature.target->creature.species] >> 1);
            spell->ring = create_randomly_rotated_effect(spell, motion);
            for (i = 9; i >= 0; i--) {
                spell->orbs[i] = create_random_radial_effect(spell, motion, i * -25, i);
            }
            play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
        }
        break;
    case ORBIT_RING_GROW:
        spell->ring->sprite->color.word += 0x040404;
        spell->ring->sprite->scale_x = spell->ring->sprite->scale_y += 0x80;
        if (spell->trail && spell->timer == 1) {
            spell->trail->flags |= NODE_REMOVE;
            object_removal_flags |= OBJECT_REMOVE_PENDING;
            spell->trail = 0;
        }
        /* fall through */
    case ORBIT_RING_HOLD:
        if (spell->timer >= 32) {
            spell->timer = 0;
            spell->effect.phase++;
        }
        break;
    case ORBIT_RING_SHRINK:
        spell->ring->sprite->color.word -= 0x040404;
        spell->ring->sprite->scale_x -= 0x80;
        spell->ring->sprite->scale_y -= 0x80;
        if (spell->timer >= 32) {
            apply_small_random_fire_hp_gain(caster->creature.target, spell->effect.variant, caster);
            spell->timer = 0;
            spell->effect.phase++;
            if (spell->ring) {
                spell->ring->flags |= NODE_REMOVE;
                object_removal_flags |= OBJECT_REMOVE_PENDING;
                spell->ring = 0;
            }
            for (i = 9; i >= 0; i--) {
                if (spell->orbs[i]) {
                    spell->orbs[i]->flags |= NODE_REMOVE;
                    object_removal_flags |= OBJECT_REMOVE_PENDING;
                    spell->orbs[i] = 0;
                }
            }
        }
        break;
    case ORBIT_RING_WAIT_PARTS:
        if (!spell->busy) {
            g_dungeon_status.active_actor = 0;
            NODE_MARK_REMOVE(spell);
        }
        break;
    case ORBIT_RING_FLY_ASTRAY:
        motion->x.w.i += motion->velocity_x.w.i;
        motion->y.w.i += motion->velocity_y.w.i;
        motion->z.w.i += motion->velocity_z.w.i;
        if (spell->trail) {
            *spell->trail->position = *motion;
        }
        if (spell->timer > spell->duration) {
            if (spell->trail) {
                spell->trail->flags |= NODE_REMOVE;
                object_removal_flags |= OBJECT_REMOVE_PENDING;
                spell->trail = 0;
            }
            spell->effect.phase = ORBIT_RING_WAIT_PARTS;
            spell->timer = 0;
        }
        break;
    }
    spell->busy = 0;
}
