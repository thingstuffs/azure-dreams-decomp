/* Flies the spell to the tile ahead of the player and grows a wall there, if the tile takes one and fewer than 32
 * temporary actors exist. */
#include "shared/vector.h"
#include "engine/graphics/sprite_animation.h"
#include "dungeon/spell/deorock/storm_wall_sprites.h"
#include "shared/dungeon_height_query.h"
#include "shared/dungeon_status.h"
#include "dungeon/system/random.h"
#include "shared/sprite_frame_state.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "dungeon/item.h"
#include "engine/scene.h"
#include "engine/entity.h"
#include "dungeon/level.h"
#include "sdk/libc.h"
#include "dungeon/effect.h"
#include "dungeon/system.h"
#include "shared/dir_step.h"
#include "shared/object_flags.h"
#include "shared/object_node_flags.h"
#include "shared/audio_commands.h"
#include "shared/direction.h"
#include "dungeon/actor/position.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "shared/monster_ids.h"

/* Tracks Deorock's flight to the tile ahead of the player and its attempt to create a Wall of Storm. */
enum WallOfStormSpellPhase {
    WALL_OF_STORM_SPELL_BEGIN = 0, /* set up, turn the caster toward the tile ahead of the player */
    WALL_OF_STORM_SPELL_AT_CASTER = 1, /* stay at the caster until it lets the spell go, then choose the tile */
    WALL_OF_STORM_SPELL_FLY = 2, /* fly to the tile */
    WALL_OF_STORM_SPELL_GROW = 3, /* wait 49 ticks, then create the actor */
    WALL_OF_STORM_SPELL_WAIT_PARTS = 4, /* wait until no part is left, then remove */
    WALL_OF_STORM_SPELL_FLY_IN_VAIN = 5, /* fly there without creating an actor: the tile cannot take one, or the limit is reached */
};

void update_deorock_spell(TransformSpellState *spell, ObjectPosition *position, SpriteFrameState *sprite) {
    struct {
        ObjectPosition target;
        SVECTOR offset;
    } travel;
    ObjectPosition *target;
    u16 facing_and_tile_flags[2];
    ActorRecord *source_actor;
    ObjectNodeHeader *visual;
    SpriteFrameState *attachment_sprite;
    s16 height_result;
    s16 duration_steps;
    s32 x_distance;
    s32 max_distance_fixed;
    s32 axis_index;
    s32 y_distance;
    s32 z_distance;
    s32 hit_points;
    s32 hp_roll;
    u8 stored_hp;
    u16 source_height;
    u8 power;
    ObjectNodeHeader *source_node;
    SpriteFrameState *source_sprite;
    ActorRecord *created_actor;
    ObjectPosition *source_position;

    source_actor = spell->spell.caster;
    spell->ticks++;
    switch (spell->spell.phase) {
    case WALL_OF_STORM_SPELL_BEGIN:
        source_sprite = NODE_HEADER(source_actor)->sprite;
        source_actor->creature.facing = get_rounded_facing_and_rounding_flag(
            source_sprite->tile_x, source_sprite->tile_y,
            reference_tile_object.tile_x + dir_step_x[FACING_DIRECTION(primary_actor_record->creature.facing)],
            reference_tile_object.tile_y + dir_step_y[FACING_DIRECTION(primary_actor_record->creature.facing)],
            &facing_and_tile_flags[0]);
        spell->ticks = 0;
        spell->spell.phase++;
        spell->direction = FACING_DIRECTION(source_actor->creature.facing);
        spell->kind = WALL_SPAWN_NONE;
        spell->visual = NULL;
        sprite->color.word = COLOR_NEUTRAL;
        /* fallthrough */
    case WALL_OF_STORM_SPELL_AT_CASTER:
        source_node = NODE_HEADER(source_actor);
        attachment_sprite = source_node->sprite;
        if ((get_sprite_attachment_offset(attachment_sprite->source, attachment_sprite, &travel.offset, 0) != NULL) ||
            (source_node->sprite->flags & SPRITE_OFFSCREEN)) {
            source_position = source_node->position;
            position->x.w.i = source_position->x.w.i;
            position->y.w.i = source_position->y.w.i;
            source_height = source_position->z.w.i;
            position->z.w.i = source_height;
            if (!(source_node->sprite->flags & SPRITE_OFFSCREEN)) {
                position->x.w.i += travel.offset.vx;
                position->y.w.i += travel.offset.vy;
                position->z.w.i += travel.offset.vz;
            } else {
                position->z.w.i = source_height - 64;
            }
            if (*spell->spell.context & ACTION_SPELL_RELEASED) {
                target = &travel.target;
                /* BUG: `|` where `&` was meant, so the test is always true and the flag is never
                 * consulted. Retail compiles it as written. */
                if ((source_node->flags | NODE_EFFECT_STRUCK) != 0) {
                    spell->tile_x = reference_tile_object.tile_x +
                                    dir_step_x[FACING_DIRECTION(primary_actor_record->creature.facing)];
                    spell->tile_y = reference_tile_object.tile_y +
                                    dir_step_y[FACING_DIRECTION(primary_actor_record->creature.facing)];
                } else {
                    spell->tile_x = reference_tile_object.tile_x + dir_step_x[spell->direction];
                    spell->tile_y = reference_tile_object.tile_y + dir_step_y[spell->direction];
                }
                target->x.w.i = tile_center(spell->tile_x);
                target->y.w.i = tile_center(spell->tile_y);
                target->z.w.i = primary_actor_record->creature.ground_height - HEIGHT_STEP;
                height_result = get_surface_height_at_record(target);
                target->z.w.i = height_result;
                spell->height = height_result;
                get_offset_map_cell_value_and_flags(spell->tile_x - 1, spell->tile_y, MAP_DIR_POS_X,
                                                    &facing_and_tile_flags[1]);
                if (facing_and_tile_flags[1] & TILE_OCCUPANT_COUNT_MASK) {
                    target->z.v = primary_actor_record->creature.ground_height << 16;
                    spell->spell.phase = WALL_OF_STORM_SPELL_FLY_IN_VAIN;
                } else {
                    if (target->z.w.i > TERRAIN_NO_FLOOR) {
                        target->z.v = primary_actor_record->creature.ground_height << 16;
                        spell->spell.phase = WALL_OF_STORM_SPELL_FLY_IN_VAIN;
                    } else if (is_position_blocked_or_without_floor(target->x.w.i, target->y.w.i, target->z.w.i) != 0) {
                        target->z.v = primary_actor_record->creature.ground_height << 16;
                        spell->spell.phase = WALL_OF_STORM_SPELL_FLY_IN_VAIN;
                    } else if (increment_bounded_counter() == 0) {
                        target->z.v = primary_actor_record->creature.ground_height << 16;
                        spell->spell.phase = WALL_OF_STORM_SPELL_FLY_IN_VAIN;
                    } else {
                        /* BUG: `|` where `&` was meant, so the test is always true and the flag is never
                         * consulted. Retail compiles it as written. */
                        if ((source_node->flags | NODE_EFFECT_STRUCK) != 0) {
                            spell->kind = WALL_SPAWN_PLAYER_SIDE;
                        } else {
                            spell->kind = WALL_SPAWN_OTHER_SIDE;
                        }
                        spell->spell.phase++;
                    }
                }
                axis_index = 1;
                x_distance = abs(target->x.w.i - position->x.w.i);
                travel.offset.vx = x_distance;
                y_distance = target->y.w.i - position->y.w.i;
                y_distance = abs(y_distance);
                travel.offset.vy = y_distance;
                z_distance = target->z.w.i - position->z.w.i;
                z_distance = abs(z_distance);
                travel.offset.vz = z_distance;
                spell->duration = x_distance;
                do {
                    if ((&travel.offset.vx)[axis_index] > spell->duration) {
                        spell->duration = (&travel.offset.vx)[axis_index];
                    }
                    axis_index++;
                } while (axis_index < 3);
                max_distance_fixed = (u16)spell->duration << 16;
                duration_steps = (max_distance_fixed >> 20) + (max_distance_fixed >> 21);
                spell->duration = duration_steps;
                if (duration_steps == 0) {
                    spell->duration = 1;
                }
                position->velocity_x.v = (target->x.v - position->x.v) / spell->duration;
                position->velocity_y.v = (target->y.v - position->y.v) / spell->duration;
                position->velocity_z.v = (target->z.v - position->z.v) / spell->duration;
                create_wall_of_storm_arc_sprite(spell, position, spell->duration);
                create_wall_of_storm_arc_sprite(spell, position, spell->duration);
                create_wall_of_storm_arc_sprite(spell, position, spell->duration);
                spell->ticks = 0;
            }
        }
        break;
    case WALL_OF_STORM_SPELL_FLY:
        position->x.v += position->velocity_x.v;
        position->y.v += position->velocity_y.v;
        position->z.v += position->velocity_z.v;
        if (spell->ticks >= spell->duration) {
            play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
            spell->visual = create_growing_wall_sprite(spell, position);
            spell->ticks = 0;
            spell->spell.phase++;
        }
        break;
    case WALL_OF_STORM_SPELL_GROW:
        if (spell->ticks >= 49) {
            if (spell->kind != WALL_SPAWN_NONE) {
                init_monster_from_stats(
                    created_actor = spawn_wall_of_storm(spell->kind, spell->tile_x, spell->tile_y, spell->height),
                    MONSTER_WALL_OF_STORM);
                hp_roll = generate_random_value();
                power = spell->spell.variant;
                hit_points = (power >> 1) + (power * 2) + (hp_roll & 3) + 0x10;
                stored_hp = hit_points;
                if (hit_points >= SPELL_WALL_HP_OVERFLOW) {
                    stored_hp = SPELL_WALL_HP_MAX;
                }
                created_actor->creature.hp = stored_hp;
                created_actor->creature.max_hp = stored_hp;
                select_record_entry_and_value(NODE_HEADER(created_actor)->sprite, wall_of_storm_sprite_sources,
                                              spell->visual->sprite->frame_index);
            }
            visual = spell->visual;
            if (visual != NULL) {
                visual->flags |= NODE_REMOVE;
                object_removal_flags |= OBJECT_REMOVE_PENDING;
            }
            spell->ticks = 0;
            spell->spell.phase++;
        }
        break;
    case WALL_OF_STORM_SPELL_WAIT_PARTS:
        if (spell->active == 0) {
            g_dungeon_status.active_actor = NULL;
            NODE_MARK_REMOVE(spell);
        }
        break;
    case WALL_OF_STORM_SPELL_FLY_IN_VAIN:
        position->x.v += position->velocity_x.v;
        position->y.v += position->velocity_y.v;
        position->z.v += position->velocity_z.v;
        if (spell->ticks >= spell->duration) {
            spell->spell.phase = WALL_OF_STORM_SPELL_WAIT_PARTS;
            spell->ticks = 0;
        }
        break;
    }
    spell->active = 0;
}
