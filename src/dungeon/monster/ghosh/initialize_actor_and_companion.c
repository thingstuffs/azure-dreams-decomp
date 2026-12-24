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
void *initialize_actor_and_companion(s16 mode_flags, s32 tile_x, s32 tile_y, s32 spawn_height)
{
    s32 spawn_mode;
    s32 companion_tile_x;
    s32 companion_tile_y;
    ActorRecord *work_copy;
    s32 saved_tile_x;
    s16 saved_tile_y;
    ObjectNodeHeader *object;
    ActorRecord *work;
    ObjectPosition *part_a;
    SpriteFrameState *part_b;
    u8 *callback;
    ActorRecord *spawned;
    s32 mode_kind;
    u16 saved_height;

    work = 0;
    saved_tile_x = tile_x;
    saved_tile_y = tile_y;
    object = allocate_list_node(0x112, &scene_object_list_anchor.next);
    saved_height = spawn_height;
    if (object != 0) {
        work = NODE_BODY(object);
        ghosh_actor_node = object;
        object->update_callback = update_ghosh_actor;
        work->species = MONSTER_GHOSH;
        register_node(object, project_sprite_chain);

        callback = ghosh_frame_set_3;
        part_a = object->position;
        work_copy = work;
        part_a->z.w.i = spawn_height;
        part_b = object->sprite;
        mode_kind = mode_flags & 3;
        part_b->frameTable = callback;
        part_b->tile_x = saved_tile_x;

        part_b->tile_y = saved_tile_y;
        if (mode_kind == 1) {
            work->flags14 |= (ACTOR_CLASS_ENABLED | ACTOR_PARTY_MEMBER);
            work->flags1C |= (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
        } else if (mode_kind >= 2) {
            work->flags14 |= ACTOR_CLASS_ENABLED;
            work->flags1C |= ACTOR_PLAYER_SIDE;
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
        work->carried_item.kind = ITEM_KIND_COIN;
        work->carried_item.subtype = 3;
        work->carried_item.amount = random_dungeon_range_16(0x10, 0x18);
        work->carried_item.flags = 1;
    }

    spawn_mode = mode_flags;
    companion_tile_x = saved_tile_x + 1;
    tile_y = saved_tile_y << 16;
    companion_tile_y = tile_y >> 16;
    spawned = allocate_boss_actor(spawn_mode, companion_tile_x, companion_tile_y, saved_height);
    retain_spawn_resource(spawned->species, 1);
    func_80042640(spawned, spawned->species);
    spawned->town_monster_slot = 0xFF;
    spawned->ai_mode = 0;
    return work;
}
