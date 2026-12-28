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
ActorRecord *initialize_actor_and_companion(s16 mode_flags, s16 tile_x, s16 tile_y, s16 spawn_height)
{
    ActorRecord *work_copy;
    ObjectNodeHeader *object;
    ActorRecord *work;
    ObjectPosition *part_a;
    SpriteFrameState *part_b;
    u8 *callback;
    ActorRecord *spawned;
    s32 mode_kind;

    work = 0;
    object = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (object != 0) {
        work = NODE_BODY(object);
        ghosh_actor_node = object;
        object->update_callback = update_ghosh_actor;
        work->creature.species = MONSTER_GHOSH;
        register_node(object, project_sprite_chain);

        callback = ghosh_idle_direction_frames;
        part_a = object->position;
        work_copy = work;
        part_a->z.w.i = spawn_height;
        part_b = object->sprite;
        mode_kind = mode_flags & MONSTER_SPAWN_SIDE_MASK;
        part_b->frameTable = callback;
        part_b->tile_x = tile_x;

        part_b->tile_y = tile_y;
        if (mode_kind == MONSTER_SPAWN_FAMILIAR) {
            work->creature.property_flags |= (ACTOR_BASE_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
            work->creature.state_flags |= (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
        } else if (mode_kind >= MONSTER_SPAWN_HELPER) {
            work->creature.property_flags |= ACTOR_BASE_PLAYER_SIDE;
            work->creature.state_flags |= ACTOR_PLAYER_SIDE;
        }

        initialize_actor_sprite_and_animation(object, part_a, part_b, mode_flags);

        work_copy->action_id = ACTOR_STATE_NONE;
        work_copy->route_room = -1;
        work_copy->action_callback.handler = update_main_actor_action_and_facing;
        work_copy->tail.scratch.ghosh.relink_enabled = 0;
        /* Reset the low bytes of the callback scratch words. */
        work_copy->tail.scratch.ghosh.progress.parts.mode = 0;
        work_copy->tail.scratch.ghosh.state = 0;
        part_b->flags |= SPRITE_HIDDEN;
        try_move_actor_to_valid_position(work_copy, part_a, part_b, work);
        work->creature.carried_item.kind = ITEM_KIND_COIN;
        work->creature.carried_item.subtype = ITEM_GOLD_COIN;
        work->creature.carried_item.amount = random_dungeon_range_16(0x10, 0x18);
        work->creature.carried_item.flags = 1;
    }

    spawned = create_selfi_actor(mode_flags, tile_x + 1, tile_y, spawn_height);
    retain_spawn_resource(spawned->creature.species, MONSTER_SLOT_FLOOR);
    func_80042640(spawned, spawned->creature.species);
    spawned->creature.town_monster_slot = TOWN_MONSTER_NONE;
    spawned->creature.ai_mode = FAMILIAR_USES_ALL;
    return work;
}
