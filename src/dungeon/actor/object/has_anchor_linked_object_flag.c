#include "dungeon/player.h"
#include "common.h"
#include "dungeon/actor/object.h"
#include "shared/record_ptrs.h"
#include "shared/actor_property_flags.h"



/* Return whether an enabled object has either linked object flagged with bit 0x10000. */
s32 has_anchor_linked_object_flag(ActorRecord *object) {
    s32 slot_index;
    ActorRecord *linked_object;

    if (object->flags14 & ACTOR_PARTY_MEMBER) {
        slot_index = 1;
        do {
            linked_object = dungeon_actor_ring_anchor->tail.player.familiars[slot_index];
            if ((linked_object != NULL) && (linked_object->status_flags & 0x10000)) {
                return 1;
            }
            slot_index -= 1;
        } while (slot_index >= 0);
    }
    return 0;
}
