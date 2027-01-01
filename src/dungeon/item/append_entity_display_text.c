#include "engine/item.h"
#include "shared/monster_ids.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"
#include "dungeon/item/message.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "dungeon/item.h"

#include "shared/dungeon_floor.h"
#include "shared/object_node.h"

/* Copies the selected record text without its terminator and returns the output end. */
u8 *append_entity_display_text(ActorRecord *record, u8 *out) {
    const u8 *src;

    if ((dungeon_player_actor->actor.creature.state_flags & ACTOR_BLIND) &&
        record->creature.species != MONSTER_PLAYER) {
        src = unseen_actor_name_pointer;
    } else if (record->creature.property_flags & ACTOR_PARTY_MEMBER) {
        src = record->creature.name;
    } else if (record->creature.species == MONSTER_STEALTH && (record->action_data.height >> 16) != STEALTH_VISIBLE) {
        src = unseen_actor_name_pointer;
    } else {
        src = monster_species_table[0][record->creature.species].name;
    }
    while (*src != 0) {
        *out++ = *src++;
    }
    return out;
}
