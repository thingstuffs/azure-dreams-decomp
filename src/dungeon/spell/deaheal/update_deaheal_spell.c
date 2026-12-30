#include "common.h"
#include "shared/vector.h"
#include "dungeon/effect.h"
#include "dungeon/effect/orbit_ring_spell.h"
#include "dungeon/spell/deaheal/ring_sprites_and_fire_healing.h"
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

#define DEAHEAL_ORB_COUNT 10

/* SpellEffectHeader.phase of update_deaheal_spell. */
enum OrbitRingPhase {
    ORBIT_RING_BEGIN = 0,
    ORBIT_RING_AT_CASTER = 1, /* stay at the caster until it lets the spell go, then aim */
    ORBIT_RING_FLY = 2, /* to the target, then create the ring and the ten sprites */
    ORBIT_RING_GROW = 3, /* the ring grows and brightens for 32 ticks */
    ORBIT_RING_HOLD = 4, /* 32 ticks */
    /* Shrink and dim the ring for 32 ticks, then heal the target unless the spell is reflected. */
    ORBIT_RING_SHRINK = 5,
    ORBIT_RING_WAIT_PARTS = 6, /* wait until no part is left, then remove */
    ORBIT_RING_FLY_ASTRAY = 7, /* without a target, fly ahead */
};

/* The longest axis determines flight time at 16 units per tick. */
#define SET_RING_FLIGHT_DURATION(duration, delta, axis) { \
    (duration) = (delta).vx; \
    for ((axis) = 1; (axis) < 3; (axis)++) { \
        if ((&(delta).vx)[axis] > (duration)) { \
            (duration) = (&(delta).vx)[axis]; \
        } \
    } \
    (duration) >>= 4; \
    if ((duration) == 0) { \
        (duration) = 1; \
    } \
}

static __inline__ void advance_ring_trail(OrbitRingSpell *spell, ObjectPosition *motion) {
    motion->x.w.i += motion->velocity_x.w.i;
    motion->y.w.i += motion->velocity_y.w.i;
    motion->z.w.i += motion->velocity_z.w.i;
    if (spell->trail) {
        *spell->trail->position = *motion;
    }
}

void update_deaheal_spell(OrbitRingSpell *spell, ObjectPosition *position, SpriteFrameState *sprite) {
    ActorRecord *caster = spell->effect.caster;
    ObjectPosition destination;
    SVECTOR delta;
    ObjectNodeHeader *caster_node;
    ObjectPosition *target_position;
    int i;
    ObjectPosition *caster_position;
    u16 tile_x, tile_y;
    s16 end_tile_x, end_tile_y;
    s16 grid_x, grid_y;
    s16 height;
    int end_x, end_y;

    spell->timer++;
    spell->spin = (spell->spin + 64) % ANGLE_FULL_TURN;
    spell->orbit = (spell->orbit + 128) % ANGLE_FULL_TURN;
    switch (spell->effect.phase) {
    case ORBIT_RING_BEGIN:
        spell->timer = 0;
        spell->effect.phase++;
        spell->direction = FACING_DIRECTION(caster->creature.facing);
        spell->ring = NULL;
        for (i = 0; i < DEAHEAL_ORB_COUNT; i++) {
            spell->orbs[i] = NULL;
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

        position->x.w.i = caster_position->x.w.i;
        position->y.w.i = caster_position->y.w.i;
        position->z.w.i = caster_position->z.w.i;
        if (!(caster_node->sprite->flags & SPRITE_OFFSCREEN)) {
            position->x.w.i += delta.vx;
            position->y.w.i += delta.vy;
            position->z.w.i += delta.vz;
        } else {
            position->z.w.i -= 64;
        }
        if (!(*spell->effect.context & ACTION_SPELL_RELEASED)) {
            break;
        }
        if (caster->creature.target) {
            target_position = NODE_HEADER(caster->creature.target)->position;
            delta.vx = abs(target_position->x.w.i - position->x.w.i);
            delta.vy = abs(target_position->y.w.i - position->y.w.i);
            delta.vz = abs(target_position->z.w.i -
                           (entity_height_offsets[caster->creature.target->creature.species] >> 1) - position->z.w.i);
            SET_RING_FLIGHT_DURATION(spell->duration, delta, i);
            position->velocity_x.w.i = (target_position->x.w.i - position->x.w.i) / spell->duration;
            position->velocity_y.w.i = (target_position->y.w.i - position->y.w.i) / spell->duration;
            position->velocity_z.w.i =
                (target_position->z.w.i - (entity_height_offsets[caster->creature.target->creature.species] >> 1) -
                 position->z.w.i) /
                spell->duration;
            spell->effect.phase++;
        } else {
            i = 0;
            tile_x = caster_node->sprite->tile_x;
            tile_y = caster_node->sprite->tile_y;
            end_tile_x = tile_x;
            end_tile_y = tile_y;
            while (i < SPELL_ASTRAY_TILE_LIMIT) { /* Search up to eight tiles ahead and aim at the far edge of the last reachable tile. */
                grid_x = tile_x;
                grid_y = tile_y;
                if (is_next_tile_blocked_or_without_floor(tile_origin(grid_x), tile_origin(grid_y),
                                                          caster->creature.ground_height,
                                                          spell->direction << DIRECTION_SHIFT)) {
                    break;
                }
                height = sample_terrain_surface_height(tile_center(grid_x + dir_step_x[spell->direction]),
                                                       tile_center(grid_y + dir_step_y[spell->direction]),
                                                       caster->creature.ground_height - HEIGHT_STEP);
                if (height > TERRAIN_NO_FLOOR || (s16)(height - caster->creature.ground_height) <
                                                     -SPELL_ASTRAY_MAX_RISE) {
                    break;
                }
                i++;
                tile_x += dir_step_x[spell->direction];
                tile_y += dir_step_y[spell->direction];
                end_tile_y = tile_y;
                end_tile_x = tile_x;
            }
            target_position = &destination;
            end_x = tile_origin(end_tile_x) + (dir_step_x[spell->direction] + 1) * (TILE_SIZE / 2);
            target_position->x.w.i = end_x;
            end_y = tile_origin(end_tile_y) + (dir_step_y[spell->direction] + 1) * (TILE_SIZE / 2);
            target_position->y.w.i = end_y;
            target_position->z.w.i = position->z.w.i;
            delta.vx = abs(target_position->x.w.i - position->x.w.i);
            delta.vy = abs(target_position->y.w.i - position->y.w.i);
            delta.vz = abs(target_position->z.w.i - position->z.w.i);
            SET_RING_FLIGHT_DURATION(spell->duration, delta, i);
            position->velocity_x.v = (target_position->x.v - position->x.v) / spell->duration;
            position->velocity_y.v = (target_position->y.v - position->y.v) / spell->duration;
            position->velocity_z.v = (target_position->z.v - position->z.v) / spell->duration;
            spell->effect.phase = ORBIT_RING_FLY_ASTRAY;
        }
        spell->trail = create_randomly_rotated_sprite(spell, position);
        spell->timer = 0;
        break;
    case ORBIT_RING_FLY:
        advance_ring_trail(spell, position);
        if (spell->timer >= spell->duration) {
            spell->timer = 0;
            spell->spin = 0;
            spell->orbit = ANGLE_HALF_TURN;
            spell->effect.phase++;
            target_position = NODE_HEADER(caster->creature.target)->position;
            position->x.w.i = target_position->x.w.i;
            position->y.w.i = target_position->y.w.i;
            position->z.w.i =
                target_position->z.w.i - (entity_height_offsets[caster->creature.target->creature.species] >> 1);
            spell->ring = create_randomly_rotated_effect(spell, position);
            for (i = 9; i >= 0; i--) {
                spell->orbs[i] = create_random_radial_effect(spell, position, i * -25, i);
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
            spell->trail = NULL;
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
                spell->ring = NULL;
            }
            for (i = 9; i >= 0; i--) {
                if (spell->orbs[i]) {
                    spell->orbs[i]->flags |= NODE_REMOVE;
                    object_removal_flags |= OBJECT_REMOVE_PENDING;
                    spell->orbs[i] = NULL;
                }
            }
        }
        break;
    case ORBIT_RING_WAIT_PARTS:
        if (!spell->busy) {
            g_dungeon_status.active_actor = NULL;
            NODE_MARK_REMOVE(spell);
        }
        break;
    case ORBIT_RING_FLY_ASTRAY:
        advance_ring_trail(spell, position);
        if (spell->timer > spell->duration) {
            if (spell->trail) {
                spell->trail->flags |= NODE_REMOVE;
                object_removal_flags |= OBJECT_REMOVE_PENDING;
                spell->trail = NULL;
            }
            spell->effect.phase = ORBIT_RING_WAIT_PARTS;
            spell->timer = 0;
        }
        break;
    }
    spell->busy = 0;
}
