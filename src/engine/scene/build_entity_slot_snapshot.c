#include "shared/actor_status_ids.h"
#include "common.h"
#include "shared/entity.h"
#include "town/shop/item_lookup.h"
#include "engine/scene.h"
#include "slus.h"
#include "engine/entity.h"
#include "engine/util.h"
#include "shared/actor_status_flags.h"
#include "shared/monster_ids.h"

/* Return the stride index relative to base, or -1 when it reaches the limit. */
short get_bounded_stride_index(unsigned int address, unsigned int base, unsigned short stride, unsigned short limit) {
    unsigned int index = (address - base) / stride;
    if (index >= limit) {
        return -1;
    }
    return index;
}

/* Prepare source slot state and copy it into a snapshot with resolved slot indices. */
void build_entity_slot_snapshot(TownSlotSnapshot *snapshot, ActorRecord *actor) {
    end_actor_status_effects(actor, STATUS_GO_WILD);
    take_status_slot_value(actor, STATUS_NO_TILE_OCCUPANCY);
    end_actor_status_effects(actor, STATUS_REVERSAL);
    end_actor_status_effects(actor, STATUS_DAMAGE_GUARD);

    if (actor->creature.mp == 0) {
        if (actor->creature.species != MONSTER_PLAYER) {
            actor->creature.state_flags |= ACTOR_MP_EMPTY;
        }
    }

    copy_words_forward(snapshot, actor, SLOT_SNAPSHOT_PREFIX_WORDS);

    /* The equipped weapon and shield pointers are serialized as indices into the 20-entry item table. */
    snapshot->weapon_index =
        get_bounded_stride_index((unsigned long)actor->creature.weapon, (unsigned long)GAME_STATE->items,
                                 DUNGEON_ITEM_BYTES, CARRIED_ITEM_COUNT);
    snapshot->shield_index =
        get_bounded_stride_index((unsigned long)actor->creature.shield, (unsigned long)GAME_STATE->items,
                                 DUNGEON_ITEM_BYTES, CARRIED_ITEM_COUNT);
    snapshot->talent_flags = actor->creature.talent_flags;
}
