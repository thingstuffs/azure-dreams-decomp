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

void update_rise_spell(OrbitBurstSpell *spell, ObjectPosition *motion, SpriteFrameState *sprite) {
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
        spell->busy = 0;
        spell->core = 0;
        for (i = 0; i < 32; i++) {
            spell->orbs[i] = 0;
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
        if (!(spell->flags & 1)) {
            register_node(NODE_HEADER(spell), draw_orbit_burst_by_phase);
            spell->flags |= 1;
        }
        if (!(*spell->effect.context & ACTION_SPELL_RELEASED)) {
            break;
        }
        if (caster->creature.target) {
            target_position = NODE_HEADER(caster->creature.target)->position;
            delta.vx = abs(target_position->x.w.i - motion->x.w.i);
            delta.vy = abs(target_position->y.w.i - motion->y.w.i);
            delta.vz = abs(caster->creature.target->creature.ground_height - motion->z.w.i);
            spell->duration = delta.vx;
            for (i = 1; i < 3; i++) {
                s16 distance = (&delta.vx)[i];
                if (distance > spell->duration) {
                    spell->duration = distance;
                }
            }
            spell->duration >>= 5;
            if (spell->duration == 0) {
                spell->duration = 1;
            }
            motion->velocity_x.w.i = (target_position->x.w.i - motion->x.w.i) / spell->duration;
            motion->velocity_y.w.i = (target_position->y.w.i - motion->y.w.i) / spell->duration;
            motion->velocity_z.w.i = (caster->creature.target->creature.ground_height - motion->z.w.i) / spell->duration;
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
            target_position->z.w.i = motion->z.w.i + 32;
            delta.vx = abs(target_position->x.w.i - motion->x.w.i);
            delta.vy = abs(target_position->y.w.i - motion->y.w.i);
            delta.vz = abs(target_position->z.w.i - motion->z.w.i);
            spell->duration = delta.vx;
            for (i = 1; i < 3; i++) {
                s16 distance = (&delta.vx)[i];
                if (distance > spell->duration) {
                    spell->duration = distance;
                }
            }
            spell->duration >>= 5;
            if (spell->duration == 0) {
                spell->duration = 1;
            }
            motion->velocity_x.v = (target_position->x.v - motion->x.v) / spell->duration;
            motion->velocity_y.v = (target_position->y.v - motion->y.v) / spell->duration;
            motion->velocity_z.v = (target_position->z.v - motion->z.v) / spell->duration;
            spell->effect.phase = ORBIT_BURST_FLY_ASTRAY;
        }
        spell->timer = 0;
        spell->age = 0;
        break;
    case ORBIT_BURST_FLY:
        motion->x.w.i += motion->velocity_x.w.i;
        motion->y.w.i += motion->velocity_y.w.i;
        motion->z.w.i += motion->velocity_z.w.i;
        if (spell->timer >= spell->duration) {
            spell->timer = 0;
            spell->effect.phase++;
            target_position = NODE_HEADER(caster->creature.target)->position;
            motion->x.w.i = target_position->x.w.i;
            motion->y.w.i = target_position->y.w.i;
            motion->z.w.i = caster->creature.target->creature.ground_height;
            spell->core = create_effect_sprite_at(motion);
            play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
        } else {
            allocate_effect_at_coordinates(spell, motion);
        }
        break;
    case ORBIT_BURST_ARRIVE:
        if (spell->timer >= 16) {
            for (i = 31; i >= 0; i--) {
                spell->orbs[i] = create_orbit_sprite_at_index(motion, i);
            }
            spell->timer = 0;
            spell->effect.phase++;
        }
        break;
    case ORBIT_BURST_ORBIT:
        if (!(spell->timer & 3)) {
            spawn_sprite_at_random_radial_offset(motion);
        }
        if (spell->timer >= 32) {
            spell->timer = 0;
            spell->effect.phase++;
            if (spell->core) {
                spell->core->flags |= NODE_REMOVE;
                object_removal_flags |= OBJECT_REMOVE_PENDING;
                spell->core = 0;
            }
            for (i = 31; i >= 0; i--) {
                if (spell->orbs[i]) {
                    spell->orbs[i]->flags |= NODE_REMOVE;
                    object_removal_flags |= OBJECT_REMOVE_PENDING;
                    spell->orbs[i] = 0;
                }
            }
        }
        break;
    case ORBIT_BURST_HIT:
        if (spell->timer >= 16) {
            apply_attack_power_and_element_effects(caster->creature.target, 19, spell->effect.variant, ACTOR_ELEMENT_FIRE, spell->direction << DIRECTION_SHIFT,
                                                   caster, 1);
            spell->timer = 0;
            spell->effect.phase++;
        }
        break;
    case ORBIT_BURST_WAIT_PARTS:
        if (!spell->busy) {
            g_dungeon_status.active_actor = 0;
            NODE_MARK_REMOVE(spell);
        }
        break;
    case ORBIT_BURST_FLY_ASTRAY:
        if (spell->timer < 5 && spell->timer <= spell->duration) {
            motion->x.w.i += motion->velocity_x.w.i * spell->timer;
            motion->y.w.i += motion->velocity_y.w.i * spell->timer;
            motion->z.w.i += motion->velocity_z.w.i * spell->timer;
            create_random_rotation_effect_sprite(spell, motion);
            motion->x.w.i -= motion->velocity_x.w.i * spell->timer;
            motion->y.w.i -= motion->velocity_y.w.i * spell->timer;
            motion->z.w.i -= motion->velocity_z.w.i * spell->timer;
        } else if (spell->timer <= spell->duration) {
            if (spell->duration < 4) {
                motion->x.w.i += motion->velocity_x.w.i * (spell->duration + 1);
                motion->y.w.i += motion->velocity_y.w.i * (spell->duration + 1);
                motion->z.w.i += motion->velocity_z.w.i * (spell->duration + 1);
                create_random_rotation_effect_sprite(spell, motion);
                motion->x.w.i -= motion->velocity_x.w.i * spell->duration;
                motion->y.w.i -= motion->velocity_y.w.i * spell->duration;
                motion->z.w.i -= motion->velocity_z.w.i * spell->duration;
            } else {
                motion->x.w.i += motion->velocity_x.w.i * 5;
                motion->y.w.i += motion->velocity_y.w.i * 5;
                motion->z.w.i += motion->velocity_z.w.i * 5;
                create_random_rotation_effect_sprite(spell, motion);
                motion->x.w.i -= motion->velocity_x.w.i * 4;
                motion->y.w.i -= motion->velocity_y.w.i * 4;
                motion->z.w.i -= motion->velocity_z.w.i * 4;
            }
        } else if (spell->timer <= spell->duration + 4 && spell->timer <= spell->duration * 2) {
            motion->x.w.i += motion->velocity_x.w.i;
            motion->y.w.i += motion->velocity_y.w.i;
            motion->z.w.i += motion->velocity_z.w.i;
        } else {
            spell->effect.phase = ORBIT_BURST_WAIT_PARTS;
            spell->timer = 0;
        }
        break;
    }
    spell->busy = 0;
}
