#include "engine/node/allocation.h"
#include "dungeon/monster/ghosh/entries.h"
#include "shared/actor_status_flags.h"
#include "engine/node/registration.h"
#include "dungeon/monster/ghosh.h"
#include "shared/actor_property_flags.h"
#include "common.h"
#include "dungeon/system/random_range.h"
#include "shared/monster_ids.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "dungeon/actor/animation.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "engine/entity.h"
#include "dungeon/monster/ghosh_frames.h"
#include "dungeon/actor/state_ids.h"
#include "shared/item_ids.h"

struct ObjectNodeHeader;

/*
 * Creates Ghosh and its companion one tile to the right, stores both nodes, and retains the
 * companion's resources.
 */
ActorRecord *spawn_ghosh_and_companion(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height) {
    ActorRecord *actor;
    ObjectNodeHeader *object;
    ActorRecord *spawned_actor;
    ObjectPosition *position;
    SpriteFrameState *sprite;
    u8 *direction_frames;
    ActorRecord *selfi_actor;
    s32 spawn_side;

    spawned_actor = NULL;
    object = alloc_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (object != NULL) {
        spawned_actor = NODE_BODY(object);
        ghosh_actor_node = object;
        object->update_callback = update_ghosh_motion_and_facing;
        spawned_actor->creature.species = MONSTER_GHOSH;
        register_node(object, project_sprite_chain);

        direction_frames = ghosh_idle_direction_frames;
        position = object->position;
        actor = spawned_actor;
        position->z.w.i = spawn_height;
        sprite = object->sprite;
        spawn_side = spawn_flags & MONSTER_SPAWN_SIDE_MASK;
        sprite->frameTable = direction_frames;
        sprite->tile_x = tile_x;

        sprite->tile_y = tile_y;
        if (spawn_side == MONSTER_SPAWN_FAMILIAR) {
            spawned_actor->creature.property_flags |= (ACTOR_BASE_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
            spawned_actor->creature.state_flags |= (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
        } else if (spawn_side >= MONSTER_SPAWN_HELPER) {
            spawned_actor->creature.property_flags |= ACTOR_BASE_PLAYER_SIDE;
            spawned_actor->creature.state_flags |= ACTOR_PLAYER_SIDE;
        }

        init_actor_sprite_and_animation(object, position, sprite, spawn_flags);

        actor->action_id = ACTOR_STATE_NONE;
        actor->route_room = ROUTE_ROOM_NONE;
        actor->action_callback.handler = update_ghosh_turn;
        actor->tail.scratch.ghosh.turn_choice_enabled = 0;
        /* Reset the low bytes of the callback scratch words. */
        actor->tail.scratch.ghosh.mode = GHOSH_END_NOT_PENDING;
        actor->tail.scratch.ghosh.return_effect_active = GHOSH_RETURN_IDLE;
        sprite->flags |= SPRITE_HIDDEN;
        try_move_actor_to_valid_position(actor, position, sprite, spawned_actor);
        spawned_actor->creature.carried_item.kind = ITEM_KIND_COIN;
        spawned_actor->creature.carried_item.subtype = ITEM_GOLD_COIN;
        spawned_actor->creature.carried_item.amount = random_dungeon_range_16(0x10, 0x18);
        spawned_actor->creature.carried_item.flags = COIN_VALUE_TENS;
    }

    selfi_actor = spawn_selfi(spawn_flags, tile_x + 1, tile_y, spawn_height);
    retain_spawn_resource(selfi_actor->creature.species, MONSTER_SLOT_FLOOR);
    init_monster_from_stats(selfi_actor, selfi_actor->creature.species);
    selfi_actor->creature.town_monster_slot = TOWN_MONSTER_NONE;
    selfi_actor->creature.ai_mode = FAMILIAR_USES_ALL;
    return spawned_actor;
}
