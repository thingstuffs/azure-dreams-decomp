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








#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "shared/actor_status_flags.h"
#include "dungeon/level/tile.h"
#include "dungeon/level/movement_limits.h"
#include "shared/audio_commands.h"
#include "dungeon/level/terrain_surface_height_api.h"



/* GlacierIceBody.phase. */
enum IceBlockPhase {
    ICE_BLOCK_APPEAR = 0, /* the colour comes up in ten ticks */
    ICE_BLOCK_WAIT = 1, /* thirty ticks */
    ICE_BLOCK_ADVANCE = 2, /* tile by tile, with an actor in the way pushed along, until the way is blocked; an actor whose own way is blocked is hit */
    ICE_BLOCK_BREAK = 10, /* the pieces fly */
    ICE_BLOCK_BROKEN = 11, /* ten ticks */
    ICE_BLOCK_REMOVE = 12,
};

/* Moves the ice and the actors it pushes along the tiles, checks terrain and occupants, and deals damage when the way
 * is blocked. */
void update_glacier_ice(GlacierIceBody *effect, ObjectPosition *motion, SpriteFrameState *sprite)
{
    u16 collision_flags;
    ActorRecord *owner;
    ObjectNodeHeader *object;
    ObjectNodeHeader *new_object;
    SpriteFrameState *display;
    ObjectPosition *transform;
    s32 blocked;
    s32 coord_base;
    ActorRecord *object_data;
    s32 burst_index;
    s32 object_y;
    s32 floor_height;
    s32 tile_x;
    ActorRecord *effect_owner;

    effect_owner = effect->owner;
    owner = effect_owner;
    switch (effect->phase) {
    case ICE_BLOCK_APPEAR:
        effect->timer++;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = (effect->timer << 7) / 10;
        if (effect->timer < 10) {
            return;
        }
        effect->timer = 0;
        effect->phase++;
        return;

    case ICE_BLOCK_WAIT:
        effect->timer++;
        if (effect->timer < 30) {
            return;
        }
        effect->phase++;
        effect->timer = 0;
        motion->velocity_x.v = glacier_direction_offsets[effect->direction].x << 20;
        motion->velocity_y.v = glacier_direction_offsets[effect->direction].y << 20;
        play_sound_if_enabled(AUDIO_MONSTER_STRIKE_1);
        return;

    case ICE_BLOCK_ADVANCE:
        if (tile_center(effect->tile_x) == motion->x.w.i) {
            if (tile_center(effect->tile_y) == motion->y.w.i) {
                effect->next_tile_blocked = 0;
                get_offset_map_cell_value_and_flags(effect->tile_x, effect->tile_y,
                              effect->direction, &collision_flags);
                if (collision_flags & (TILE_BLOCKED | TILE_HOVER_ONLY)) {
                    effect->next_tile_blocked = 1;
                }
                effect->tile_x += glacier_direction_offsets[effect->direction].x;
                effect->tile_y += glacier_direction_offsets[effect->direction].y;
                coord_base = tile_center(effect->tile_x);
                object_y = tile_center(effect->tile_y);
                if (effect->next_tile_blocked == 0) {
                    if (is_position_blocked_or_without_floor(coord_base, object_y,
                                       motion->z.w.i) != 0) {
                        effect->next_tile_blocked = 1;
                    }
                    if (effect->next_tile_blocked == 0) {
                        if (find_wall_or_rock_on_tile(owner, effect->tile_x,
                                          effect->tile_y,
                                          motion->z.w.i) != 0) {
                            effect->next_tile_blocked = 1;
                        }
                    }
                    if (effect->next_tile_blocked == 0) {
                        floor_height = sample_terrain_surface_height(coord_base, object_y,
                                              motion->z.w.i - 0x20);
                        if (floor_height >= TERRAIN_NO_FLOOR) {
                            effect->next_tile_blocked = 1;
                        } else if (floor_height > motion->z.w.i + 0x20) {
                            effect->next_tile_blocked = 1;
                        } else if (floor_height < motion->z.w.i) {
                            effect->next_tile_blocked = 1;
                        }
                    }
                }
                if (effect->next_tile_blocked == 1) {
                    effect->phase = ICE_BLOCK_BREAK;
                    effect->timer = 0;
                    motion->velocity_y.v = 0;
                    motion->velocity_x.v = 0;
                    object = effect->start_tile_actor;
                    if (object == 0) {
                        return;
                    }
                    object_data = NODE_BODY(object);
                    display = object->sprite;
                    transform = object->position;
                    object_data->creature.property_flags &= ~ACTOR_MOTION_HELD;
                    set_record_integer_tile_center(transform, display->tile_x, display->tile_y);
                    set_tile_flags_or_count_occupant(display->tile_x, display->tile_y,
                                  (object_data->creature.state_flags & ACTOR_PLAYER_SIDE) ? TILE_PLAYER_SIDE_COUNT_MASK : TILE_OTHER_SIDE_COUNT_MASK);
                    refresh_actor_proximity_state(object_data);
                    return;
                }

                if (effect->actor_ahead == 0) {
                    new_object = find_eligible_actor_on_tile(owner,
                                (u16)effect->tile_x,
                                (u16)effect->tile_y,
                                motion->z.w.i);
                    effect->actor_ahead = new_object;
                    if (new_object == 0) {
                        goto secondary_object;
                    }
                    object = new_object;
                    object_data = NODE_BODY(object);
                    display = object->sprite;
                    object_data->creature.property_flags |= ACTOR_MOTION_HELD;
                    update_map_cell_flags_with_item_limit(display->tile_x, display->tile_y,
                                  (object_data->creature.state_flags & ACTOR_PLAYER_SIDE) ? TILE_PLAYER_SIDE_COUNT_MASK : TILE_OTHER_SIDE_COUNT_MASK);
                }
            }
        }
        if (effect->actor_ahead != 0) {
            object = effect->actor_ahead;
            display = object->sprite;
            transform = object->position;
            object_data = NODE_BODY(object);
            if (tile_center(display->tile_x) == transform->x.w.i) {
                if (tile_center(display->tile_y) == transform->y.w.i) {
                    get_offset_map_cell_value_and_flags(display->tile_x, display->tile_y,
                                  effect->direction, &collision_flags);
                    blocked = (collision_flags & (TILE_BLOCKED | TILE_HOVER_ONLY)) != 0;
                    display->tile_x += glacier_direction_offsets[effect->direction].x;
                    display->tile_y += glacier_direction_offsets[effect->direction].y;
                    coord_base = tile_center(display->tile_x);
                    object_y = tile_center(display->tile_y);

                    if (!blocked) {
                        if (is_position_blocked_or_without_floor(coord_base, object_y,
                                           transform->z.w.i) != 0) {
                            blocked = 1;
                        }
                    }
                    if (!blocked) {
                        if (find_wall_or_rock_on_tile(owner, display->tile_x,
                                          display->tile_y,
                                          motion->z.w.i) != 0) {
                            blocked = 1;
                        }
                    }
                    if (!blocked) {
                        floor_height = sample_terrain_surface_height(coord_base, object_y,
                                              object_data->creature.ground_height - HEIGHT_STEP);
                        if (floor_height >= TERRAIN_NO_FLOOR) {
                            blocked = 1;
                        } else if (floor_height > object_data->creature.ground_height + 0x20) {
                            blocked = 1;
                        } else if (floor_height < object_data->creature.ground_height) {
                            blocked = 1;
                        }
                    }

                    if (find_eligible_actor_on_tile(object_data, display->tile_x,
                                      display->tile_y, object_data->creature.ground_height) != 0) {
                        blocked = 1;
                    }
                    if (blocked == 1) {
                        object_data->creature.property_flags &= ~ACTOR_MOTION_HELD;
                        display->tile_x -=
                            glacier_direction_offsets[effect->direction].x;
                        display->tile_y -=
                            glacier_direction_offsets[effect->direction].y;
                        set_record_integer_tile_center(transform, display->tile_x, display->tile_y);
                        set_tile_flags_or_count_occupant(display->tile_x, display->tile_y,
                                      (object_data->creature.state_flags & ACTOR_PLAYER_SIDE) ? TILE_PLAYER_SIDE_COUNT_MASK : TILE_OTHER_SIDE_COUNT_MASK);
                        refresh_actor_proximity_state(object_data);
                        effect->phase = ICE_BLOCK_BREAK;
                        effect->timer = 0;
                        motion->velocity_y.v = 0;
                        motion->velocity_x.v = 0;
                        apply_attack_power_and_element_effects(object_data, 7, owner->creature.level, ACTOR_ELEMENT_WATER | HIT_NOT_REFLECTED,
                                      owner->creature.facing, (void *)((unsigned long)owner | 0xA0000000), 2);

                        new_object = effect->start_tile_actor;
                        if (new_object == 0) {
                            return;
                        }
                        object = new_object;
                        object_data = NODE_BODY(object);
                        display = object->sprite;
                        transform = object->position;
                        object_data->creature.property_flags &= ~ACTOR_MOTION_HELD;
                        set_record_integer_tile_center(transform, display->tile_x, display->tile_y);
                        set_tile_flags_or_count_occupant(display->tile_x, display->tile_y,
                                      (object_data->creature.state_flags & ACTOR_PLAYER_SIDE) ? TILE_PLAYER_SIDE_COUNT_MASK : TILE_OTHER_SIDE_COUNT_MASK);
                        refresh_actor_proximity_state(object_data);
                        return;
                    }
                }
            }
            if ((display->tile_x - glacier_direction_offsets[effect->direction].x) * TILE_SIZE + TILE_SIZE / 2 !=
                transform->x.w.i ||
                (display->tile_y - glacier_direction_offsets[effect->direction].y) * TILE_SIZE + TILE_SIZE / 2 !=
                transform->y.w.i) {
                floor_height = sample_terrain_surface_height(tile_center(display->tile_x),
                    tile_center(display->tile_y),
                                      object_data->creature.ground_height);
                if (transform->z.w.i < floor_height) {
                    transform->z.w.i += 0x10;
                    object_data->creature.ground_height = floor_height;
                }
            }
            transform->x.v += motion->velocity_x.v;
            transform->y.v += motion->velocity_y.v;

        }

secondary_object:
        new_object = effect->start_tile_actor;
        if (new_object != 0) {
            object = new_object;
            display = object->sprite;
            transform = object->position;
            object_data = NODE_BODY(object);
            if (tile_center(display->tile_x) == transform->x.w.i &&
                tile_center(display->tile_y) == transform->y.w.i) {
                display->tile_x +=
                    glacier_direction_offsets[effect->direction].x;
                display->tile_y +=
                    glacier_direction_offsets[effect->direction].y;
            } else {
                floor_height = sample_terrain_surface_height(tile_center(display->tile_x),
                    tile_center(display->tile_y),
                                      object_data->creature.ground_height);
                if (transform->z.w.i < floor_height) {
                    transform->z.w.i += 0x10;
                    object_data->creature.ground_height = floor_height;
                }
            }
            transform->x.v += motion->velocity_x.v;
            transform->y.v += motion->velocity_y.v;
        }

        tile_x = effect->tile_x;
        if (tile_center(tile_x - glacier_direction_offsets[effect->direction].x) ==
                motion->x.w.i &&
            tile_center(effect->tile_y - glacier_direction_offsets[effect->direction].y) ==
                motion->y.w.i) {
            motion->x.v += motion->velocity_x.v;
            motion->y.v += motion->velocity_y.v;
            return;
        }
        coord_base = tile_center(tile_x);
        object_y = tile_center(effect->tile_y);
        floor_height = sample_terrain_surface_height(coord_base, object_y, motion->z.w.i);
        if (motion->z.w.i < floor_height) {
            motion->z.w.i += 0x10;
        }
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        return;

    case ICE_BLOCK_BREAK:
        for (burst_index = 0; burst_index < 16; burst_index++) {
            spawn_directional_particle(effect, motion, sprite);
        }
        for (burst_index = 0; burst_index < 16; burst_index++) {
            spawn_brief_directional_particle(effect, motion, sprite);
        }
        play_sound_if_enabled(0x80B);
        effect->timer = 0;
        effect->phase++;
        sprite->flags |= SPRITE_HIDDEN;

    /* fallthrough */
    case ICE_BLOCK_BROKEN:
        effect->timer++;
        if (effect->timer < 10) {
            return;
        }
        effect->timer = 0;
        effect->phase++;
        return;

    case ICE_BLOCK_REMOVE:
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
