
struct ObjectNodeHeader;
#include "common.h"
#include "dungeon/monster/ghosh/entries.h"
#include "dungeon/monster/ghosh.h"
#include "shared/sys_flags.h"
#include "shared/actor_action_flags.h"
#include "shared/dungeon_floor.h"
#include "shared/record_ptrs.h"
#include "dungeon/item.h"
#include "dungeon/level.h"



/* Leave the map screen and release the two attached objects. */
void leave_map_screen_and_release_objects(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3)
{
    s32 i;
    ActorRecord *object;
    ActorRecord *actor;

    actor = NODE_BODY(ghosh_actor_node);
    /* BYTES: The halfword cast keeps the body address separate from the field displacement. (bytes-20261221-m11) */
    *(u16 *)&actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
    dungeon_floor_flags &= 0xF7FFFFFF;
    system_update_flags &= 0xFFF6;
    reset_timed_sequence_data();
    func_8016E264();

    i = 0;
    do {
        object = dungeon_actor_ring_anchor->tail.player.familiars[i];
        if (object != 0) {
            insert_node_before_primary_actor(NODE_HEADER(object));
        }
        i++;
    } while (i < 2);
}
