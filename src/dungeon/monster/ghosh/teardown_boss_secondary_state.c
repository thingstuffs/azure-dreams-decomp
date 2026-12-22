
struct ObjectNodeHeader;
#include "common.h"
#include "dungeon/monster/ghosh.h"
#include "shared/sys_flags.h"
#include "shared/actor_action_flags.h"
#include "shared/dungeon_floor.h"
#include "shared/record_ptrs.h"
#include "dungeon/item.h"
#include "dungeon/level.h"



/* Dungeon teardown: clear the on-screen/status flag bits, run both shutdown hooks, and release the two objects held in the actor table. */
void teardown_boss_secondary_state(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3) {
    s32 i;
    ActorRecord *object;
    ActorRecord *actor;
    u16 *flags = (&system_update_flags);

    actor = NODE_BODY(ghosh_boss_node);
    /*
     * BUG: the Ghosh dialogue script releases this companion (clearing ghosh_boss_node) before it calls
     * this teardown, so the node is null and the AND below reaches the halfword at 0x00000066. Harmless
     * on PS1: the low 64 KB is mapped kernel RAM, so the store does not fault and only clears bit 15.
     */
    /* BYTES: The halfword cast keeps the body address separate from the field displacement. (bytes-20261221-m12) */
    *(u16 *)&actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
    dungeon_floor_flags &= 0xF7FFFFFF;
    flags[0] &= 0xFFF6;
    reset_timed_sequence_data();
    func_80173ED0();

    i = 0;
    do {
        object = dungeon_actor_ring_anchor->tail.player.familiars[i];
        if (object != 0) {
            insert_node_before_primary_actor(NODE_HEADER(object));
        }
        i++;
    } while (i < 2);
}
