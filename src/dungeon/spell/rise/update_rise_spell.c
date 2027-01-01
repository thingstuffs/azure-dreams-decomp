#include "common.h"
#include "shared/vector.h"
#include "dungeon/effect/orbit_burst_spell.h"
#include "dungeon/effect/motion.h"
#include "dungeon/effect/screen.h"
#include "dungeon/level.h"
#include "dungeon/level/tile_flags.h"
#include "dungeon/system.h"
#include "engine/node/registration.h"
#include "engine/scene.h"
#include "sdk/abs.h"
#include "shared/dir_step.h"
#include "shared/dungeon_status.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/level/movement_limits.h"
#include "shared/audio_commands.h"
#include "shared/direction.h"
#include "shared/actor_property_flags.h"

#define RISE_ORB_COUNT 32

#define ORBIT_FLIGHT_TICKS(ticks, delta, axis) { \
    (ticks) = (delta).vx; \
    for (axis = 1; axis < 3; axis++) { \
        if ((&(delta).vx)[axis] > (ticks)) { \
            (ticks) = (&(delta).vx)[axis]; \
        } \
    } \
    (ticks) >>= 5; \
    if ((ticks) == 0) { \
        (ticks) = 1; \
    } \
}

#define EMIT_RISE_TRAIL(spell, motion, ahead, rewind) { \
    (motion)->x.w.i += (motion)->velocity_x.w.i * (ahead); \
    (motion)->y.w.i += (motion)->velocity_y.w.i * (ahead); \
    (motion)->z.w.i += (motion)->velocity_z.w.i * (ahead); \
    create_random_rotation_effect_sprite(spell, motion); \
    (motion)->x.w.i -= (motion)->velocity_x.w.i * (rewind); \
    (motion)->y.w.i -= (motion)->velocity_y.w.i * (rewind); \
    (motion)->z.w.i -= (motion)->velocity_z.w.i * (rewind); \
}

/* Fly to the target, surround it with orbiting sprites and strike 16 ticks after marking them for removal.
 * Without a target, leave a trail ahead of the caster and skip the hit. */
void update_rise_spell(OrbitBurstSpell *spell, ObjectPosition *position, SpriteFrameState *sprite) {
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
    spell->age++;
    switch (spell->effect.phase) {
    case ORBIT_BURST_BEGIN:
        spell->timer = 0;
        spell->effect.phase++;
        spell->direction = FACING_DIRECTION(caster->creature.facing);
        spell->age = 0;
        spell->child_updates = 0;
        spell->core = NULL;
        for (i = 0; i < RISE_ORB_COUNT; i++) {
            spell->orbs[i] = NULL;
        }
        sprite->color.word = COLOR_NEUTRAL;
        /* fall through */
    case ORBIT_BURST_AT_CASTER:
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
        if (!(spell->flags & ORBIT_BURST_DRAW_REGISTRATION_ATTEMPTED)) {
            register_node(NODE_HEADER(spell), draw_orbit_burst_by_phase);
            spell->flags |= ORBIT_BURST_DRAW_REGISTRATION_ATTEMPTED;
        }
        if (!(*spell->effect.context & ACTION_SPELL_RELEASED)) {
            break;
        }
        if (caster->creature.target) {
            target_position = NODE_HEADER(caster->creature.target)->position;
            delta.vx = abs(target_position->x.w.i - position->x.w.i);
            delta.vy = abs(target_position->y.w.i - position->y.w.i);
            delta.vz = abs(caster->creature.target->creature.ground_height - position->z.w.i);
            ORBIT_FLIGHT_TICKS(spell->duration, delta, i);
            position->velocity_x.w.i = (target_position->x.w.i - position->x.w.i) / spell->duration;
            position->velocity_y.w.i = (target_position->y.w.i - position->y.w.i) / spell->duration;
            position->velocity_z.w.i =
                (caster->creature.target->creature.ground_height - position->z.w.i) / spell->duration;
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
            end_x = ((end_tile_x << 16) >> 10) + ((dir_step_x[spell->direction] + 1) << 5);
            target_position->x.w.i = end_x;
            end_y = ((end_tile_y << 16) >> 10) + ((dir_step_y[spell->direction] + 1) << 5);
            target_position->y.w.i = end_y;
            target_position->z.w.i = position->z.w.i + 32;
            delta.vx = abs(target_position->x.w.i - position->x.w.i);
            delta.vy = abs(target_position->y.w.i - position->y.w.i);
            delta.vz = abs(target_position->z.w.i - position->z.w.i);
            ORBIT_FLIGHT_TICKS(spell->duration, delta, i);
            position->velocity_x.v = (target_position->x.v - position->x.v) / spell->duration;
            position->velocity_y.v = (target_position->y.v - position->y.v) / spell->duration;
            position->velocity_z.v = (target_position->z.v - position->z.v) / spell->duration;
            spell->effect.phase = ORBIT_BURST_FLY_ASTRAY;
        }
        spell->timer = 0;
        spell->age = 0;
        break;
    case ORBIT_BURST_FLY:
        position->x.w.i += position->velocity_x.w.i;
        position->y.w.i += position->velocity_y.w.i;
        position->z.w.i += position->velocity_z.w.i;
        if (spell->timer >= spell->duration) {
            spell->timer = 0;
            spell->effect.phase++;
            target_position = NODE_HEADER(caster->creature.target)->position;
            position->x.w.i = target_position->x.w.i;
            position->y.w.i = target_position->y.w.i;
            position->z.w.i = caster->creature.target->creature.ground_height;
            spell->core = create_effect_sprite_at(position);
            play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
        } else {
            create_effect_at_coordinates(spell, position);
        }
        break;
    case ORBIT_BURST_ARRIVE:
        if (spell->timer >= 16) {
            for (i = 31; i >= 0; i--) {
                spell->orbs[i] = create_orbit_sprite_at_index(position, i);
            }
            spell->timer = 0;
            spell->effect.phase++;
        }
        break;
    case ORBIT_BURST_ORBIT:
        if (!(spell->timer & 3)) {
            spawn_sprite_at_random_radial_offset(position);
        }
        if (spell->timer >= 32) {
            spell->timer = 0;
            spell->effect.phase++;
            if (spell->core) {
                spell->core->flags |= NODE_REMOVE;
                object_removal_flags |= OBJECT_REMOVE_PENDING;
                spell->core = NULL;
            }
            for (i = 31; i >= 0; i--) {
                if (spell->orbs[i]) {
                    spell->orbs[i]->flags |= NODE_REMOVE;
                    object_removal_flags |= OBJECT_REMOVE_PENDING;
                    spell->orbs[i] = NULL;
                }
            }
        }
        break;
    case ORBIT_BURST_HIT:
        if (spell->timer >= 16) {
            apply_attack_power_and_element_effects(caster->creature.target, 19, spell->effect.variant,
                                                   ACTOR_ELEMENT_FIRE, spell->direction << DIRECTION_SHIFT, caster, 1);
            spell->timer = 0;
            spell->effect.phase++;
        }
        break;
    case ORBIT_BURST_WAIT_PARTS:
        if (!spell->child_updates) {
            g_dungeon_status.active_actor = NULL;
            NODE_MARK_REMOVE(spell);
        }
        break;
    case ORBIT_BURST_FLY_ASTRAY:
        if (spell->timer < 5 && spell->timer <= spell->duration) {
            EMIT_RISE_TRAIL(spell, position, spell->timer, spell->timer);
        } else if (spell->timer <= spell->duration) {
            if (spell->duration < 4) {
                EMIT_RISE_TRAIL(spell, position, spell->duration + 1, spell->duration);
            } else {
                EMIT_RISE_TRAIL(spell, position, 5, 4);
            }
        } else if (spell->timer <= spell->duration + 4 && spell->timer <= spell->duration * 2) {
            position->x.w.i += position->velocity_x.w.i;
            position->y.w.i += position->velocity_y.w.i;
            position->z.w.i += position->velocity_z.w.i;
        } else {
            spell->effect.phase = ORBIT_BURST_WAIT_PARTS;
            spell->timer = 0;
        }
        break;
    }
    spell->child_updates = 0;
}
