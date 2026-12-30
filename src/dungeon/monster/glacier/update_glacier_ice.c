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

static __inline__ void step_pushed_actor_height(ActorRecord *actor, SpriteFrameState *sprite,
                                                ObjectPosition *position) {
    s32 floor_height = sample_terrain_surface_height(tile_center(sprite->tile_x),
                                                     tile_center(sprite->tile_y), actor->creature.ground_height);

    if (position->z.w.i < floor_height) {
        position->z.w.i += 16;
        actor->creature.ground_height = floor_height;
    }
}

/* Base power of the ice block hit against a trapped actor. */
#define GLACIER_CRUSH_BASE_POWER 7 /* Apply water damage when the ice can no longer push its victim */

/* Runs Glacier's ice: it slides tile by tile, taking actors along, and breaks when the way is blocked. An actor
 * pushed ahead is hit if that actor cannot go on. */
void update_glacier_ice(GlacierIceBody *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    u16 collision_flags;
    ActorRecord *owner;
    ObjectNodeHeader *pushed_actor_node;
    SpriteFrameState *pushed_actor_sprite;
    ObjectPosition *pushed_actor_position;
    s32 blocked;
    s32 probe_x;
    ActorRecord *carried_actor;
    s32 burst_index;
    s32 probe_y;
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
        position->velocity_x.v = glacier_direction_offsets[effect->direction].x << 20;
        position->velocity_y.v = glacier_direction_offsets[effect->direction].y << 20;
        play_sound_if_enabled(AUDIO_MONSTER_STRIKE_1);
        return;

    case ICE_BLOCK_ADVANCE:
        if (tile_center(effect->tile_x) == position->x.w.i) {
            if (tile_center(effect->tile_y) == position->y.w.i) {
                effect->next_tile_blocked = 0;
                get_offset_map_cell_value_and_flags(effect->tile_x, effect->tile_y,
                                                    effect->direction, &collision_flags);
                if (collision_flags & (TILE_BLOCKED | TILE_HOVER_ONLY)) {
                    effect->next_tile_blocked = 1;
                }
                effect->tile_x += glacier_direction_offsets[effect->direction].x;
                effect->tile_y += glacier_direction_offsets[effect->direction].y;
                probe_x = tile_center(effect->tile_x);
                probe_y = tile_center(effect->tile_y);
                if (effect->next_tile_blocked == 0) {
                    if (is_position_blocked_or_without_floor(probe_x, probe_y,
                                                             position->z.w.i) != 0) {
                        effect->next_tile_blocked = 1;
                    }
                    if (effect->next_tile_blocked == 0) {
                        if (find_wall_or_rock_on_tile(owner, effect->tile_x,
                                                      effect->tile_y,
                                                      position->z.w.i) != NULL) {
                            effect->next_tile_blocked = 1;
                        }
                    }
                    if (effect->next_tile_blocked == 0) {
                        floor_height = sample_terrain_surface_height(probe_x, probe_y,
                                                                     position->z.w.i - HEIGHT_STEP);
                        if (floor_height >= TERRAIN_NO_FLOOR) {
                            effect->next_tile_blocked = 1;
                        } else if (floor_height > position->z.w.i + HEIGHT_STEP) {
                            effect->next_tile_blocked = 1;
                        } else if (floor_height < position->z.w.i) {
                            effect->next_tile_blocked = 1;
                        }
                    }
                }
                if (effect->next_tile_blocked == 1) {
                    effect->phase = ICE_BLOCK_BREAK;
                    effect->timer = 0;
                    position->velocity_y.v = 0;
                    position->velocity_x.v = 0;
                    pushed_actor_node = effect->start_tile_actor;
                    if (pushed_actor_node == NULL) {
                        return;
                    }
                    carried_actor = NODE_BODY(pushed_actor_node);
                    pushed_actor_sprite = pushed_actor_node->sprite;
                    pushed_actor_position = pushed_actor_node->position;
                    carried_actor->creature.property_flags &= ~ACTOR_MOTION_HELD;
                    set_record_integer_tile_center(pushed_actor_position, pushed_actor_sprite->tile_x,
                                                   pushed_actor_sprite->tile_y);
                    set_tile_flags_or_count_occupant(pushed_actor_sprite->tile_x, pushed_actor_sprite->tile_y,
                                                     (carried_actor->creature.state_flags & ACTOR_PLAYER_SIDE)
                                                         ? TILE_PLAYER_SIDE_COUNT_MASK
                                                         : TILE_OTHER_SIDE_COUNT_MASK);
                    refresh_actor_proximity_state(carried_actor);
                    return;
                }

                if (effect->actor_ahead == NULL) {
                    effect->actor_ahead = find_eligible_actor_on_tile(owner,
                                                                      (u16)effect->tile_x,
                                                                      (u16)effect->tile_y,
                                                                      position->z.w.i);
                    if (effect->actor_ahead != NULL) {
                        pushed_actor_node = effect->actor_ahead;
                        carried_actor = NODE_BODY(pushed_actor_node);
                        pushed_actor_sprite = pushed_actor_node->sprite;
                        carried_actor->creature.property_flags |= ACTOR_MOTION_HELD;
                        update_map_cell_flags_with_item_limit(pushed_actor_sprite->tile_x, pushed_actor_sprite->tile_y,
                                                              (carried_actor->creature.state_flags & ACTOR_PLAYER_SIDE)
                                                                  ? TILE_PLAYER_SIDE_COUNT_MASK
                                                                  : TILE_OTHER_SIDE_COUNT_MASK);
                    }
                }
            }
        }
        if (effect->actor_ahead != NULL) {
            pushed_actor_node = effect->actor_ahead;
            pushed_actor_sprite = pushed_actor_node->sprite;
            pushed_actor_position = pushed_actor_node->position;
            carried_actor = NODE_BODY(pushed_actor_node);
            if (tile_center(pushed_actor_sprite->tile_x) == pushed_actor_position->x.w.i) {
                if (tile_center(pushed_actor_sprite->tile_y) == pushed_actor_position->y.w.i) {
                    get_offset_map_cell_value_and_flags(pushed_actor_sprite->tile_x, pushed_actor_sprite->tile_y,
                                                        effect->direction, &collision_flags);
                    blocked = (collision_flags & (TILE_BLOCKED | TILE_HOVER_ONLY)) != 0;
                    pushed_actor_sprite->tile_x += glacier_direction_offsets[effect->direction].x;
                    pushed_actor_sprite->tile_y += glacier_direction_offsets[effect->direction].y;
                    probe_x = tile_center(pushed_actor_sprite->tile_x);
                    probe_y = tile_center(pushed_actor_sprite->tile_y);

                    if (!blocked) {
                        if (is_position_blocked_or_without_floor(probe_x, probe_y,
                                                                 pushed_actor_position->z.w.i) != 0) {
                            blocked = 1;
                        }
                    }
                    if (!blocked) {
                        if (find_wall_or_rock_on_tile(owner, pushed_actor_sprite->tile_x,
                                                      pushed_actor_sprite->tile_y,
                                                      position->z.w.i) != NULL) {
                            blocked = 1;
                        }
                    }
                    if (!blocked) {
                        floor_height = sample_terrain_surface_height(
                            probe_x, probe_y, carried_actor->creature.ground_height - HEIGHT_STEP);
                        if (floor_height >= TERRAIN_NO_FLOOR) {
                            blocked = 1;
                        } else if (floor_height > carried_actor->creature.ground_height + HEIGHT_STEP) {
                            blocked = 1;
                        } else if (floor_height < carried_actor->creature.ground_height) {
                            blocked = 1;
                        }
                    }

                    if (find_eligible_actor_on_tile(carried_actor, pushed_actor_sprite->tile_x,
                                                    pushed_actor_sprite->tile_y,
                                                    carried_actor->creature.ground_height) != NULL) {
                        blocked = 1;
                    }
                    if (blocked == 1) {
                        carried_actor->creature.property_flags &= ~ACTOR_MOTION_HELD;
                        pushed_actor_sprite->tile_x -=
                            glacier_direction_offsets[effect->direction].x;
                        pushed_actor_sprite->tile_y -=
                            glacier_direction_offsets[effect->direction].y;
                        set_record_integer_tile_center(pushed_actor_position, pushed_actor_sprite->tile_x,
                                                       pushed_actor_sprite->tile_y);
                        set_tile_flags_or_count_occupant(pushed_actor_sprite->tile_x, pushed_actor_sprite->tile_y,
                                                         (carried_actor->creature.state_flags & ACTOR_PLAYER_SIDE)
                                                             ? TILE_PLAYER_SIDE_COUNT_MASK
                                                             : TILE_OTHER_SIDE_COUNT_MASK);
                        refresh_actor_proximity_state(carried_actor);
                        effect->phase = ICE_BLOCK_BREAK;
                        effect->timer = 0;
                        position->velocity_y.v = 0;
                        position->velocity_x.v = 0;
                        apply_attack_power_and_element_effects(
                            carried_actor, GLACIER_CRUSH_BASE_POWER, owner->creature.level,
                            ACTOR_ELEMENT_WATER | HIT_NOT_REFLECTED, owner->creature.facing,
                            ATTACKER_WITH_IMPACT_1(owner), 2);

                        if (effect->start_tile_actor == NULL) {
                            return;
                        }
                        pushed_actor_node = effect->start_tile_actor;
                        carried_actor = NODE_BODY(pushed_actor_node);
                        pushed_actor_sprite = pushed_actor_node->sprite;
                        pushed_actor_position = pushed_actor_node->position;
                        carried_actor->creature.property_flags &= ~ACTOR_MOTION_HELD;
                        set_record_integer_tile_center(pushed_actor_position, pushed_actor_sprite->tile_x,
                                                       pushed_actor_sprite->tile_y);
                        set_tile_flags_or_count_occupant(pushed_actor_sprite->tile_x, pushed_actor_sprite->tile_y,
                                                         (carried_actor->creature.state_flags & ACTOR_PLAYER_SIDE)
                                                             ? TILE_PLAYER_SIDE_COUNT_MASK
                                                             : TILE_OTHER_SIDE_COUNT_MASK);
                        refresh_actor_proximity_state(carried_actor);
                        return;
                    }
                }
            }
            if ((pushed_actor_sprite->tile_x - glacier_direction_offsets[effect->direction].x) * TILE_SIZE +
                        TILE_SIZE / 2 !=
                    pushed_actor_position->x.w.i ||
                (pushed_actor_sprite->tile_y - glacier_direction_offsets[effect->direction].y) * TILE_SIZE +
                        TILE_SIZE / 2 !=
                    pushed_actor_position->y.w.i) {
                step_pushed_actor_height(carried_actor, pushed_actor_sprite, pushed_actor_position);
            }
            pushed_actor_position->x.v += position->velocity_x.v;
            pushed_actor_position->y.v += position->velocity_y.v;
        }

        if (effect->start_tile_actor != NULL) {
            pushed_actor_node = effect->start_tile_actor;
            pushed_actor_sprite = pushed_actor_node->sprite;
            pushed_actor_position = pushed_actor_node->position;
            carried_actor = NODE_BODY(pushed_actor_node);
            if (tile_center(pushed_actor_sprite->tile_x) == pushed_actor_position->x.w.i &&
                tile_center(pushed_actor_sprite->tile_y) == pushed_actor_position->y.w.i) {
                pushed_actor_sprite->tile_x +=
                    glacier_direction_offsets[effect->direction].x;
                pushed_actor_sprite->tile_y +=
                    glacier_direction_offsets[effect->direction].y;
            } else {
                step_pushed_actor_height(carried_actor, pushed_actor_sprite, pushed_actor_position);
            }
            pushed_actor_position->x.v += position->velocity_x.v;
            pushed_actor_position->y.v += position->velocity_y.v;
        }

        tile_x = effect->tile_x;
        if (tile_center(tile_x - glacier_direction_offsets[effect->direction].x) ==
                position->x.w.i &&
            tile_center(effect->tile_y - glacier_direction_offsets[effect->direction].y) ==
                position->y.w.i) {
            position->x.v += position->velocity_x.v;
            position->y.v += position->velocity_y.v;
            return;
        }
        probe_x = tile_center(tile_x);
        probe_y = tile_center(effect->tile_y);
        floor_height = sample_terrain_surface_height(probe_x, probe_y, position->z.w.i);
        if (position->z.w.i < floor_height) {
            position->z.w.i += 16;
        }
        position->x.v += position->velocity_x.v;
        position->y.v += position->velocity_y.v;
        return;

    case ICE_BLOCK_BREAK:
        for (burst_index = 0; burst_index < 16; burst_index++) {
            spawn_directional_particle(effect, position, sprite);
        }
        for (burst_index = 0; burst_index < 16; burst_index++) {
            spawn_brief_directional_particle(effect, position, sprite);
        }
        play_sound_if_enabled(AUDIO_ICE_BREAK);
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
        effect_owner->tail.scratch.glacier.mode = GLACIER_ICE_REMOVED;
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
