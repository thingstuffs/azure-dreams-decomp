#include "common.h"
#include "shared/entity.h"
#include "town/shop/item_lookup.h"
#include "engine/scene.h"
#include "slus.h"
#include "engine/entity.h"
#include "engine/util.h"
#include "shared/actor_status_flags.h"

/* Prepare source slot state and copy it into a snapshot with resolved slot indices. */
void build_entity_slot_snapshot(TownSlotSnapshot *snapshot, ActorRecord *source)
{
    clear_slots_of_type(source, 0x1A);
    take_status_slot_value(source, 0x1B);
    clear_slots_of_type(source, 0x1C);
    clear_slots_of_type(source, 0x1D);

    if (source->mp == 0) {
        if (source->species != 0) {
            source->flags1C |= ACTOR_MP_EMPTY;
        }
    }

    copy_words_forward((int *)snapshot, (int *)source, 0x13);

    /* The equipped weapon and shield pointers are serialized as indices into the 20-entry item table. */
    snapshot->f4C = (u8)get_bounded_stride_index((unsigned long)source->weapon, (unsigned long)GAME_STATE->items, 4, 0x14);
    snapshot->f4D = (u8)get_bounded_stride_index((unsigned long)source->shield, (unsigned long)GAME_STATE->items, 4, 0x14);
    snapshot->f50 = source->status_flags;
}
