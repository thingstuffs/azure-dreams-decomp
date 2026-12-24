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

/* BYTES: Using the flag block changes the order of the removal updates. */
extern s32 D_800814A0;

void update_orbit_burst_spell(OrbitBurstSpell *spell, ObjectPosition *motion, SpriteFrameState *sprite) {
    ActorRecord *caster = spell->effect.caster;
    ObjectPosition destination;
    GteOffset delta;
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
    case 0:
        spell->timer = 0;
        spell->effect.phase++;
        spell->direction = FACING_DIRECTION(caster->facing);
        spell->age = 0;
        spell->busy = 0;
        spell->core = 0;
        for (i = 0; i < 32; i++) {
            spell->orbs[i] = 0;
        }
        sprite->color.word = COLOR_NEUTRAL;
        /* fall through */
    case 1:
        caster_node = NODE_HEADER(caster);
        if (!resolve_record_orientation_or_fallback(caster_node->sprite->source, caster_node->sprite, &delta.orientation, 0) &&
            !(caster_node->sprite->flags & SPRITE_OFFSCREEN)) {
            break;
        }
        caster_position = caster_node->position;

        motion->x.w.i = caster_position->x.w.i;
        motion->y.w.i = caster_position->y.w.i;
        motion->z.w.i = caster_position->z.w.i;
        if (!(caster_node->sprite->flags & SPRITE_OFFSCREEN)) {
            motion->x.w.i += delta.orientation.vx;
            motion->y.w.i += delta.orientation.vy;
            motion->z.w.i += delta.orientation.vz;
        } else {
            motion->z.w.i -= 64;
        }
        if (!(spell->flags & 1)) {
            register_node(NODE_HEADER(spell), dispatch_effect_rendering);
            spell->flags |= 1;
        }
        if (!(*spell->effect.context & 0x80)) {
            break;
        }
        if (caster->target) {
            target_position = NODE_HEADER(caster->target)->position;
            delta.distance[0] = abs(target_position->x.w.i - motion->x.w.i);
            delta.distance[1] = abs(target_position->y.w.i - motion->y.w.i);
            delta.distance[2] = abs(caster->target->ground_height - motion->z.w.i);
            spell->duration = delta.distance[0];
            for (i = 1; i < 3; i++) {
                s16 distance = delta.distance[i];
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
            motion->velocity_z.w.i = (caster->target->ground_height - motion->z.w.i) / spell->duration;
            spell->effect.phase++;
        } else {
            i = 0;
            tile_x = caster_node->sprite->tile_x;
            tile_y = caster_node->sprite->tile_y;
            end_tile_x = tile_x;
            end_tile_y = tile_y;
            while (i < 8) {
                grid_x = tile_x;
                grid_y = tile_y;
                if (check_layer_offset_height(tile_origin(grid_x), tile_origin(grid_y), caster->ground_height,
                                                   spell->direction << 9)) {
                    break;
                }
                height = sample_terrain_surface_height(tile_center(grid_x + dir_step_x[spell->direction]),
                    tile_center(grid_y + dir_step_y[spell->direction]),
                                                       caster->ground_height - HEIGHT_STEP);
                if (height > TERRAIN_NO_FLOOR || (s16)(height - caster->ground_height) < -63) {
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
            delta.distance[0] = abs(target_position->x.w.i - motion->x.w.i);
            delta.distance[1] = abs(target_position->y.w.i - motion->y.w.i);
            delta.distance[2] = abs(target_position->z.w.i - motion->z.w.i);
            spell->duration = delta.distance[0];
            for (i = 1; i < 3; i++) {
                s16 distance = delta.distance[i];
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
            spell->effect.phase = 7;
        }
        spell->timer = 0;
        spell->age = 0;
        break;
    case 2:
        motion->x.w.i += motion->velocity_x.w.i;
        motion->y.w.i += motion->velocity_y.w.i;
        motion->z.w.i += motion->velocity_z.w.i;
        if (spell->timer >= spell->duration) {
            spell->timer = 0;
            spell->effect.phase++;
            target_position = NODE_HEADER(caster->target)->position;
            motion->x.w.i = target_position->x.w.i;
            motion->y.w.i = target_position->y.w.i;
            motion->z.w.i = caster->target->ground_height;
            spell->core = create_effect_sprite_at(motion);
            play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
        } else {
            allocate_effect_at_coordinates(spell, motion);
        }
        break;
    case 3:
        if (spell->timer >= 16) {
            for (i = 31; i >= 0; i--) {
                spell->orbs[i] = create_orbit_sprite_at_index(motion, i);
            }
            spell->timer = 0;
            spell->effect.phase++;
        }
        break;
    case 4:
        if (!(spell->timer & 3)) {
            spawn_sprite_at_random_radial_offset(motion);
        }
        if (spell->timer >= 32) {
            spell->timer = 0;
            spell->effect.phase++;
            if (spell->core) {
                spell->core->flags |= NODE_REMOVE;
                D_800814A0 |= OBJECT_REMOVE_PENDING;
                spell->core = 0;
            }
            for (i = 31; i >= 0; i--) {
                if (spell->orbs[i]) {
                    spell->orbs[i]->flags |= NODE_REMOVE;
                    D_800814A0 |= OBJECT_REMOVE_PENDING;
                    spell->orbs[i] = 0;
                }
            }
        }
        break;
    case 5:
        if (spell->timer >= 16) {
            apply_attack_power_and_element_effects(caster->target, 19, spell->effect.variant, 1, spell->direction << 9,
                                                   caster, 1);
            spell->timer = 0;
            spell->effect.phase++;
        }
        break;
    case 6:
        if (!spell->busy) {
            g_dungeon_status.active_actor = 0;
            NODE_MARK_REMOVE(spell);
        }
        break;
    case 7:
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
            spell->effect.phase = 6;
            spell->timer = 0;
        }
        break;
    }
    spell->busy = 0;
}
