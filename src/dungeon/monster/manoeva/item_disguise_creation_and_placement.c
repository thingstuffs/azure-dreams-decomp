#include "shared/actor_status_flags.h"
#include "shared/actor_property_flags.h"
/* Creation and placing of a Manoeva actor. */
#include "dungeon/monster/manoeva/item_disguise_creation_and_placement.h"
#include "dungeon/effect.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor/state_ids.h"
#include "shared/monster_ids.h"
#include "dungeon/effect_callbacks_api.h"
#include "dungeon/level/tile.h"
#include "sdk/gpu_codes.h"

/* Puts Manoeva on its tile: sets room, ground height, scale and color, links it into the actor ring and counts it on
 * the tile. */
void place_manoeva_actor(ObjectNodeHeader *node, ObjectPosition *position, SpriteFrameState *sprite, s16 unused) {
    ActorRecord *actor = NODE_BODY(node);

    sprite->room_index =
        find_active_room_at_tile(sprite->tile_x, sprite->tile_y);
    set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);

    actor->creature.ground_height =
        sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                                      position->z.w.i - 32);

    sprite->scale_x = sprite->scale_y = ONE;
    sprite->color.word = GPU_COLOR_WORD(GPU_POLY_FT4, 0x808080);
    sprite->flags |= SPRITE_OFFSCREEN;
    insert_node_before_primary_actor(node);

    set_tile_flags_or_count_occupant(sprite->tile_x, sprite->tile_y,
                                     (actor->creature.state_flags & ACTOR_PLAYER_SIDE) ? TILE_PLAYER_SIDE_COUNT_MASK
                                                                                       : TILE_OTHER_SIDE_COUNT_MASK);

    actor->tail.scratch.manoeva.disguised = 1;
    actor->creature.movement_queue_state = 0;
    actor->creature.state_flags |= ACTOR_REFRESH_GROUND;
    create_tracked_effect(node, TRACKED_SHADOW_STANDARD, &sprite->frameTable, &actor->creature.facing);
}

/* Creates a Manoeva on a tile with the given sprite parts; the spawn flags set whether it joins the player's side.
 * Returns its record, or NULL. */
void *create_manoeva_actor_at_tile(s16 spawn_flags, s32 tile_x, s32 tile_y, s32 spawn_height,
                                   SpritePartCommand *sprite_source) {
    s16 saved_tile_x;
    SpriteFrameState *sprite;
    s16 saved_height;
    ActorRecord *actor;
    s16 saved_tile_y;
    s32 spawn_side;
    s16 familiar_side;
    s16 is_wild;
    s32 property_flags;
    s32 state_flags;
    ObjectPosition *position;
    ObjectNodeHeader *obj;
    ActorRecord *spawned_actor;

    spawned_actor = NULL;
    saved_tile_x = tile_x;
    saved_height = spawn_height;
    saved_tile_y = tile_y;
    obj = alloc_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (obj != NULL) {
        spawned_actor = NODE_BODY(obj);
        obj->update_callback = update_manoeva_item_disguise_motion;
        spawned_actor->creature.species = MONSTER_MANOEVA;
        register_node(obj, project_sprite_chain);

        position = obj->position;
        position->z.w.i = saved_height;
        sprite = obj->sprite;
        familiar_side = MONSTER_SPAWN_FAMILIAR;
        sprite->tile_y = saved_tile_y;
        actor = spawned_actor;
        sprite->tile_x = saved_tile_x;

        spawn_side = spawn_flags & MONSTER_SPAWN_SIDE_MASK;
        if (spawn_side == familiar_side) {
            property_flags = spawned_actor->creature.property_flags | (ACTOR_BASE_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
            state_flags = spawned_actor->creature.state_flags | (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
        } else {
            is_wild = spawn_side < MONSTER_SPAWN_HELPER;
            if (is_wild) {
                goto post_kind;
            }
            property_flags = spawned_actor->creature.property_flags | ACTOR_BASE_PLAYER_SIDE;
            state_flags = spawned_actor->creature.state_flags | ACTOR_PLAYER_SIDE;
        }
        spawned_actor->creature.property_flags = property_flags;
        spawned_actor->creature.state_flags = state_flags;

post_kind:
        place_manoeva_actor(obj, position, sprite, spawn_flags);
        actor->action_id = ACTOR_STATE_NONE;
        actor->route_room = ROUTE_ROOM_NONE;
        actor->action_callback.handler = update_manoeva_item_disguise_and_fade;
        sprite->source = sprite_source;
    }
    return spawned_actor;
}
