#include "shared/actor_status_ids.h"
#include "common.h"
#include "shared/entity.h"
#include "town/shop/item_lookup.h"
#include "engine/scene.h"
#include "slus.h"
#include "engine/entity.h"
#include "engine/util.h"
#include "shared/actor_status_flags.h"

/* Prepare source slot state and copy it into a snapshot with resolved slot indices. */
void build_entity_slot_snapshot(TownSlotSnapshot *snapshot, ActorRecord *actor)
{
    clear_slots_of_type(actor, STATUS_GO_WILD);
    take_status_slot_value(actor, STATUS_NO_TILE_OCCUPANCY);
    clear_slots_of_type(actor, STATUS_REVERSAL);
    clear_slots_of_type(actor, STATUS_DAMAGE_GUARD);

    if (actor->mp == 0) {
        if (actor->species != 0) {
            actor->flags1C |= ACTOR_MP_EMPTY;
        }
    }

    copy_words_forward(snapshot, actor, 0x13);

    /* The equipped weapon and shield pointers are serialized as indices into the 20-entry item table. */
    snapshot->f4C = get_bounded_stride_index((unsigned long)actor->weapon, (unsigned long)GAME_STATE->items, 4, 0x14);
    snapshot->f4D = get_bounded_stride_index((unsigned long)actor->shield, (unsigned long)GAME_STATE->items, 4, 0x14);
    snapshot->f50 = actor->status_flags;
}
