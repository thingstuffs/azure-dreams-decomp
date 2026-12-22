#include "dungeon/level.h"
#include "dungeon/effect/screen.h"
#include "shared/dungeon_height_query.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/level/tile_flags.h"
#include "common.h"
#include "shared/object_flags.h"
#include "shared/entity.h"
#include "dungeon/actor/state.h"
#include "dungeon/player/object.h"
#include "dungeon/system.h"
#include "dungeon/monster/glacier.h"
#include "dungeon/data.h"








typedef struct S_func_810332A4_8 {
    u8 unk_00;
    u8 pad_01[1];
    u8 unk_02;
} S_func_810332A4_8;

#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "shared/actor_status_flags.h"



/* Update a moving effect, its pushed objects, and its collision and end animations. */
/* Moves an effect and pushed actors along tiles, checks terrain and occupants, and applies damage when
 * blocked. */
void update_pushing_effect(GlacierPushEffectBody *effect, ObjectPosition *motion, SpriteFrameState *sprite)
{
    u16 collision_flags;
    ActorRecord *owner;
    ObjectNodeHeader *object;
    ObjectNodeHeader *new_object;
    SpriteFrameState *display;
    ObjectPosition *transform;
    s32 blocked;
    s32 stop_mask;
    s32 step_x;
    s32 pos_y;
    s32 cleanup_mask;
    u8 next_tile;
    s32 collision_coord;
    s32 coord_base;
    s16 converted_x;
    ActorRecord *object_data;
    s32 state;
    s32 burst_index;
    u32 check_x;
    u32 check_y;
    s32 object_y;
    s32 floor_height;
    s32 object_tile_x;
    s32 hit_state;
    s32 world_coord;
    s32 tile_x;
    s32 floor_x;
    s32 floor_y;
    s32 fade_value;
    s32 delay_pending;
    u16 timer;
    ActorRecord *effect_owner;


    effect_owner = effect->owner;
    state = ((s16)effect->phase);
    owner = effect_owner;
    switch (state) {
    case 0:
        timer = effect->timer + 1;
        effect->timer = timer;
        fade_value = ((s16)timer << 7) / 10;
        sprite->color.c.b = fade_value;
        sprite->color.c.g = fade_value;
        sprite->color.c.r = fade_value;
        fade_value = ((s16)effect->timer) < 10;
        if (fade_value) {
            return;
        }
        effect->timer = 0;
        effect->phase++;
        return;

    case 1:
        timer = effect->timer + 1;
        effect->timer = timer;
        if ((s16)timer < 30) {
            return;
        }
        effect->phase++;
        effect->timer = 0;
        motion->velocity_x.v = glacier_direction_offsets[effect->direction].x << 20;
        motion->velocity_y.v = glacier_direction_offsets[effect->direction].y << 20;
        play_sound_if_enabled(0x808);
        return;

    case 2:
        if ((effect->tile_x << 6) + 0x20 == motion->x.w.i) {
            if ((effect->tile_y << 6) + 0x20 == motion->y.w.i) {
                effect->unk_26 = 0;
                get_offset_map_cell_value_and_flags(effect->tile_x, effect->tile_y,
                              effect->direction, &collision_flags);
                if (collision_flags & 0x8400) {
                    effect->unk_26 = 1;
                }
                effect->tile_x += (u8)glacier_direction_offsets[effect->direction].x;
                collision_coord = effect->direction << 2;
                collision_coord += (s32)glacier_direction_offsets; /* BYTES: the offset is added to the table address by hand; indexing the table adds them in the other order. */
                next_tile = ((u8)effect->tile_y);
                next_tile += ((S_func_810332A4_8 *)collision_coord)->unk_02; /* BYTES: the offset is added to the table address by hand; indexing the table adds them in the other order. */
                effect->tile_y = next_tile;
                step_x = effect->tile_x;
                pos_y = effect->tile_y << 6;
                step_x <<= 6;
                hit_state = effect->unk_26;
                step_x += 0x20;
                converted_x = step_x;
                coord_base = converted_x;
                object_y = pos_y + 0x20;
                if (hit_state == 0) {
                    check_x = (u16)coord_base;
                    check_y = object_y;
                    if (check_left_tile_and_center_height(check_x, (u16)check_y,
                                       motion->z.w.i) != 0) {
                        effect->unk_26 = 1;
                    }
                    if (effect->unk_26 == 0) {
                        if (find_species_actor_on_tile(owner, (u16)(s8)((u8)effect->tile_x),
                                          (u16)(s8)((u8)effect->tile_y),
                                          motion->z.w.i) != 0) {
                            effect->unk_26 = 1;
                        }
                    }
                    if (effect->unk_26 == 0) {
                        floor_height = (s16)sample_terrain_surface_height(check_x, (u16)check_y,
                                              (u16)motion->z.w.i - 0x20);
                        if (floor_height >= 0x200) {
                            effect->unk_26 = 1;
                        } else if (floor_height > motion->z.w.i + 0x20) {
                            effect->unk_26 = 1;
                        } else if (floor_height < motion->z.w.i) {
                            effect->unk_26 = 1;
                        }
                    }
                }
                if (effect->unk_26 == 1) {
                    effect->phase = 10;
                    effect->timer = 0;
                    motion->velocity_y.v = 0;
                    motion->velocity_x.v = 0;
                    object = effect->secondary;
                    if (object == 0) {
                        return;
                    }
                    object_data = NODE_BODY(object);
                    display = object->sprite;
                    transform = object->position;
                    cleanup_mask = 0xFFEFFFFF;
                    state = object_data->flags14;
                    state &= cleanup_mask;
                    object_data->flags14 = state;
                    set_record_integer_tile_center(transform, display->tile_x, display->tile_y);
                    cycle_map_cell_flags(display->tile_x, display->tile_y,
                                  (object_data->flags1C & ACTOR_PLAYER_SIDE) ? 0x300 : 0x3000);
                    refresh_actor_proximity_state(object_data);
                    return;
                }

                if (effect->primary == 0) {
                    new_object = find_eligible_actor_on_tile(owner,
                                (u16)(s8)((u8)effect->tile_x),
                                (u16)(s8)((u8)effect->tile_y),
                                motion->z.w.i);
                    effect->primary = new_object;
                    if (new_object == 0) {
                        goto secondary_object;
                    }
                    object = new_object;
                    object_data = NODE_BODY(object);
                    display = object->sprite;
                    object_data->flags14 |= 0x100000;
                    update_map_cell_flags_with_item_limit(display->tile_x, display->tile_y,
                                  (object_data->flags1C & ACTOR_PLAYER_SIDE) ? 0x300 : 0x3000);
                }
            }
        }
        if (effect->primary != 0) {
            object = effect->primary;
            display = object->sprite;
            transform = object->position;
            object_data = NODE_BODY(object);
            if ((((volatile SpriteFrameState *)display)->tile_x << 6) + 0x20 ==
                transform->x.w.i) {
                if ((((volatile SpriteFrameState *)display)->tile_y << 6) + 0x20 ==
                    transform->y.w.i) {
                    get_offset_map_cell_value_and_flags(display->tile_x, display->tile_y,
                                  effect->direction, &collision_flags);
                    blocked = (collision_flags & 0x8400) != 0;
                    display->tile_x += (u8)glacier_direction_offsets[effect->direction].x;
                    display->tile_y += (u8)glacier_direction_offsets[effect->direction].y;
                    coord_base = (display->tile_x << 6) + 0x20;
                    object_y = (display->tile_y << 6) + 0x20;

                    if (!blocked) {
                        if (check_left_tile_and_center_height((u16)coord_base, (u16)object_y,
                                           transform->z.w.i) != 0) {
                            blocked = 1;
                        }
                    }
                    if (!blocked) {
                        if (find_species_actor_on_tile(owner, display->tile_x,
                                          display->tile_y,
                                          motion->z.w.i) != 0) {
                            blocked = 1;
                        }
                    }
                    if (!blocked) {
                        floor_height = (s16)sample_terrain_surface_height((u16)coord_base, (u16)object_y,
                                              (u16)object_data->ground_height - 0x20);
                        if (floor_height >= 0x200) {
                            blocked = 1;
                        } else if (floor_height > object_data->ground_height + 0x20) {
                            blocked = 1;
                        } else if (floor_height < object_data->ground_height) {
                            blocked = 1;
                        }
                    }

                    if (find_eligible_actor_on_tile(object_data, display->tile_x,
                                      display->tile_y, object_data->ground_height) != 0) {
                        blocked = 1;
                    }
                    if (blocked == 1) {
                        stop_mask = 0xFFEFFFFF;
                        object_data->flags14 &= stop_mask;
                        display->tile_x -=
                            (u8)glacier_direction_offsets[effect->direction].x;
                        display->tile_y -=
                            (u8)glacier_direction_offsets[effect->direction].y;
                        set_record_integer_tile_center(transform, display->tile_x, display->tile_y);
                        cycle_map_cell_flags(display->tile_x, display->tile_y,
                                      (object_data->flags1C & ACTOR_PLAYER_SIDE) ? 0x300 : 0x3000);
                        refresh_actor_proximity_state(object_data);
                        effect->phase = 10;
                        effect->timer = 0;
                        motion->velocity_y.v = 0;
                        motion->velocity_x.v = 0;
                        apply_attack_power_and_element_effects(object_data, 7, owner->level, 10,
                                      owner->facing, (void *)((unsigned long)owner | 0xA0000000), 2);

                        new_object = effect->secondary;
                        if (new_object == 0) {
                            return;
                        }
                        object = new_object;
                        object_data = NODE_BODY(object);
                        display = object->sprite;
                        transform = object->position;
                        object_data->flags14 &= stop_mask;
                        set_record_integer_tile_center(transform, display->tile_x, display->tile_y);
                        cycle_map_cell_flags(display->tile_x, display->tile_y,
                                      (object_data->flags1C & ACTOR_PLAYER_SIDE) ? 0x300 : 0x3000);
                        refresh_actor_proximity_state(object_data);
                        return;
                    }
                }
            }
            object_tile_x = display->tile_x;
            if ((object_tile_x - glacier_direction_offsets[effect->direction].x) * 64 + 0x20 !=
                transform->x.w.i ||
                (display->tile_y - glacier_direction_offsets[effect->direction].y) * 64 + 0x20 !=
                transform->y.w.i) {
                floor_height = (s16)sample_terrain_surface_height((object_tile_x << 6) | 0x20,
                                      (display->tile_y << 6) | 0x20,
                                      object_data->ground_height);
                if (transform->z.w.i < floor_height) {
                    transform->z.w.i += 0x10;
                    object_data->ground_height = floor_height;
                }
            }
            transform->x.v += motion->velocity_x.v;
            transform->y.v += motion->velocity_y.v;

        }

secondary_object:
        new_object = effect->secondary;
        if (new_object != 0) {
            object = new_object;
            display = object->sprite;
            transform = object->position;
            object_data = NODE_BODY(object);
            if ((display->tile_x << 6) + 0x20 == transform->x.w.i &&
                (display->tile_y << 6) + 0x20 == transform->y.w.i) {
                display->tile_x +=
                    (u8)glacier_direction_offsets[effect->direction].x;
                display->tile_y +=
                    (u8)glacier_direction_offsets[effect->direction].y;
            } else {
                floor_height = (s16)sample_terrain_surface_height((display->tile_x << 6) | 0x20,
                                      (display->tile_y << 6) | 0x20,
                                      object_data->ground_height);
                if (transform->z.w.i < floor_height) {
                    transform->z.w.i += 0x10;
                    object_data->ground_height = floor_height;
                }
            }
            transform->x.v += motion->velocity_x.v;
            transform->y.v += motion->velocity_y.v;
        }

        tile_x = effect->tile_x;
        if ((tile_x - glacier_direction_offsets[effect->direction].x) * 64 + 0x20 !=
            motion->x.w.i) {
            world_coord = tile_x << 6;
        } else {
            if ((effect->tile_y - glacier_direction_offsets[effect->direction].y) * 64 + 0x20 ==
                motion->y.w.i) {
                motion->x.v += motion->velocity_x.v;
                motion->y.v += motion->velocity_y.v;
                return;
            }
            world_coord = tile_x << 6;
        }
        coord_base = world_coord + 0x20;
        floor_x = coord_base & 0xFFE0;
        world_coord = effect->tile_y << 6;
        world_coord += 0x20;
        floor_y = world_coord & 0xFFE0;
        floor_height = (s16)sample_terrain_surface_height(floor_x, floor_y, motion->z.w.i);
        if (motion->z.w.i < floor_height) {
            motion->z.w.i += 0x10;
        }
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        return;

    case 10:
        for (burst_index = 0; burst_index < 16; burst_index++) {
            spawn_directional_particle(effect, motion, sprite);
        }
        for (burst_index = 0; burst_index < 16; burst_index++) {
            spawn_brief_directional_particle(effect, motion, sprite);
        }
        play_sound_if_enabled(0x80B);
        effect->timer = 0;
        effect->phase++;
        sprite->flags |= 0x80;

    /* fallthrough */
    case 11:
        timer = effect->timer + 1;
        effect->timer = timer;
        delay_pending = (s16)timer < 10;
        if (delay_pending) {
            return;
        }
        effect->timer = 0;
        effect->phase++;
        return;

    case 12:
        effect_owner->tail.scratch.glacier.mode = 0x4D;
        NODE_MARK_REMOVE(effect);

    /* fallthrough */
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    default:
        return;
    }
}
