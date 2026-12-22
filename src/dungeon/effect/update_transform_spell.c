/* Moves the spell to its target, creates the replacement actor and retires its visual. */
#include "shared/vector.h"
#include "engine/graphics/sprite_animation.h"
#include "dungeon/effect/transform.h"
#include "shared/dungeon_height_query.h"
#include "shared/dungeon_status.h"
#include "dungeon/system/random.h"
#include "shared/sprite_frame_state.h"
#include "shared/record_ptrs.h"
#include "dungeon/item.h"
#include "engine/scene.h"
#include "engine/entity.h"
#include "dungeon/level.h"
#include "sdk/libc.h"
#include "dungeon/effect.h"
#include "dungeon/system.h"
#include "shared/dir_step.h"
#include "shared/object_node_flags.h"

extern u32 D_800814A0;
s16 get_surface_height_at_record(ObjectPosition *);
void *create_actor_graphics_at_tile(); /* Unprototyped: retail call extends the result to this declared width; no shared prototype keeps it */

void update_transform_spell(TransformSpellState *spell, ObjectPosition *motion, SpriteFrameState *sprite) {
    struct {
        ObjectPosition target;
        GteOffset offset;
    } travel;
    ObjectPosition *target;
    u16 result_flags[2];
    ActorRecord *source_actor;
    ObjectNodeHeader *visual;
    SpriteFrameState *attachment_sprite;
    s16 terrain_height;
    s16 height_result;
    s16 duration_steps;
    s32 x_distance;
    s32 duration_fixed;
    s32 direction_byte_offset;
    s32 axis_count;
    s32 y_distance;
    s32 z_distance;
    s32 hit_points;
    s32 random_value;
    s32 tile_center_x;
    s32 tile_center_y;
    u8 stored_hp;
    u16 source_height;
    u8 power;
    ObjectNodeHeader *source_node;
    SpriteFrameState *source_sprite;
    ActorRecord *created_actor;
    ObjectPosition *source_position;

    source_actor = spell->spell.caster;
    spell->ticks = (u16)spell->ticks + 1;
    switch (spell->spell.phase) {
    case 0:
        source_sprite = NODE_HEADER(source_actor)->sprite;
        direction_byte_offset = (primary_actor_record->facing >> 8) & 0xE;
        source_actor->facing = get_rounded_facing_and_rounding_flag(source_sprite->tile_x, source_sprite->tile_y, D_80082E80.tile_x + dir_step_x[direction_byte_offset / 2], D_80082E80.tile_y + dir_step_y[direction_byte_offset / 2], &result_flags[0]);
        spell->ticks = 0;
        spell->spell.phase++;
        spell->direction = (source_actor->facing >> 9) & 7;
        spell->kind = 0;
        spell->visual = 0;
        sprite->color.word = 0x808080;
        /* fallthrough */
    case 1:
        source_node = NODE_HEADER(source_actor);
        attachment_sprite = source_node->sprite;
        if ((resolve_record_orientation_or_fallback(attachment_sprite->source, attachment_sprite, &travel.offset.orientation, 0) != 0) || (source_node->sprite->flags & SPRITE_OFFSCREEN)) {
            source_position = source_node->position;
            motion->x.w.i = source_position->x.w.i;
            motion->y.w.i = source_position->y.w.i;
            source_height = source_position->z.w.i;
            motion->z.w.i = source_height;
            if (!(source_node->sprite->flags & SPRITE_OFFSCREEN)) {
                motion->x.w.i = motion->x.w.i + travel.offset.distance[0];
                motion->y.w.i = motion->y.w.i + travel.offset.distance[1];
                motion->z.w.i = (u16)motion->z.w.i + travel.offset.distance[2];
            } else {
                motion->z.w.i = source_height - 0x40;
            }
            if (*spell->spell.context & 0x80) {
                target = &travel.target;
                /* BUG: `|` where `&` was meant, so the test is always true and the flag is never
                 * consulted. Retail compiles it as written. */
                if ((source_node->flags | 0x2000) != 0) {
                    spell->tile_x = D_80082E80.tile_x + dir_step_x[(primary_actor_record->facing >> 9) & 7];
                    spell->tile_y = D_80082E80.tile_y + dir_step_y[(primary_actor_record->facing >> 9) & 7];
                } else {
                    spell->tile_x = D_80082E80.tile_x + dir_step_x[spell->direction];
                    spell->tile_y = D_80082E80.tile_y + dir_step_y[spell->direction];
                }
                tile_center_x = spell->tile_x;
                tile_center_x = (tile_center_x << 6) + 0x20;
                target->x.w.i = tile_center_x;
                tile_center_y = spell->tile_y;
                tile_center_y = (tile_center_y << 6) + 0x20;
                target->y.w.i = tile_center_y;
                target->z.w.i = primary_actor_record->ground_height - 0x20;
                height_result = get_surface_height_at_record(target);
                target->z.w.i = height_result;
                spell->height = height_result;
                get_offset_map_cell_value_and_flags(spell->tile_x - 1, spell->tile_y, 0, &result_flags[1]);
                if (result_flags[1] & 0x3300) {
                    target->z.v = primary_actor_record->ground_height << 0x10;
                    spell->spell.phase = 5;
                } else {
                    terrain_height = target->z.w.i;
                    if (terrain_height >= 0x201) {
                        target->z.v = primary_actor_record->ground_height << 0x10;
                        spell->spell.phase = 5;
                    } else if (check_left_tile_and_center_height((u16)target->x.w.i, (u16)target->y.w.i, terrain_height) != 0) {
                        target->z.v = primary_actor_record->ground_height << 0x10;
                        spell->spell.phase = 5;
                    } else if (increment_bounded_counter() == 0) {
                        target->z.v = primary_actor_record->ground_height << 0x10;
                        spell->spell.phase = 5;
                    } else {
                        /* BUG: `|` where `&` was meant, so the test is always true and the flag is never
                         * consulted. Retail compiles it as written. */
                        if ((source_node->flags | 0x2000) != 0) {
                            spell->kind = 1;
                        } else {
                            spell->kind = 2;
                        }
                        spell->spell.phase++;
                    }
                }
                axis_count = 1;
                x_distance = abs((s16)(u16)target->x.w.i - motion->x.w.i);
                travel.offset.distance[0] = x_distance;
                y_distance = (s16)(u16)target->y.w.i - motion->y.w.i;
                y_distance = abs(y_distance);
                travel.offset.distance[1] = y_distance;
                z_distance = target->z.w.i - motion->z.w.i;
                z_distance = abs(z_distance);
                travel.offset.distance[2] = z_distance;
                spell->duration = x_distance;
                do {
                    if ((s16)travel.offset.distance[axis_count] > spell->duration) {
                        spell->duration = travel.offset.distance[axis_count];
                    }
                    axis_count++;
                } while (axis_count < 3);
                duration_fixed = (u16)spell->duration << 0x10;
                duration_steps = (duration_fixed >> 0x14) + (duration_fixed >> 0x15);
                spell->duration = duration_steps;
                if (duration_steps == 0) {
                    spell->duration = 1;
                }
                motion->velocity_x.v = (target->x.v - motion->x.v) / spell->duration;
                motion->velocity_y.v = (target->y.v - motion->y.v) / spell->duration;
                motion->velocity_z.v = (target->z.v - motion->z.v) / spell->duration;
                allocate_display_object_and_copy_state(spell, motion, spell->duration);
                allocate_display_object_and_copy_state(spell, motion, spell->duration);
                allocate_display_object_and_copy_state(spell, motion, spell->duration);
                spell->ticks = 0;
            }
        }
        break;
    case 2:
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        motion->z.v += motion->velocity_z.v;
        if (spell->ticks >= spell->duration) {
            play_sound_if_enabled(0x300);
            spell->visual = create_randomized_transform_effect(spell, motion);
            spell->ticks = 0;
            spell->spell.phase++;
        }
        break;
    case 3:
        if (spell->ticks >= 0x31) {
            if (spell->kind != 0) {
                init_monster_from_stats(created_actor = create_actor_graphics_at_tile(spell->kind, spell->tile_x, spell->tile_y, spell->height), 0x35);
                random_value = generate_random_value();
                power = spell->spell.variant;
                hit_points = (power >> 1) + (power * 2) + (random_value & 3) + 0x10;
                stored_hp = hit_points;
                if (hit_points >= 0x100) {
                    stored_hp = 255;
                }
                created_actor->hp = stored_hp;
                created_actor->max_hp = stored_hp;
                select_record_entry_and_value(NODE_HEADER(created_actor)->sprite, ice_wall_sprite_source, spell->visual->sprite->frame_index);
            }
            visual = spell->visual;
            if (visual != 0) {
                visual->flags |= NODE_REMOVE;
                D_800814A0 |= 0x8000;
            }
            spell->ticks = 0;
            spell->spell.phase++;
        }
        break;
    case 4:
        if (spell->active == 0) {
            g_dungeon_status.active_actor = 0;
            /* BYTES: The node's flag halfword is updated through the two bytes before the body pointer. The node header member form changes the generated code. */
            *((u16 *)spell - 1) |= 0x8000;
            D_800814A0 |= 0x8000;
        }
        break;
    case 5:
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        motion->z.v += motion->velocity_z.v;
        if (spell->ticks >= spell->duration) {
            spell->spell.phase = 4;
            spell->ticks = 0;
        }
        break;
    }
    spell->active = 0;
}
