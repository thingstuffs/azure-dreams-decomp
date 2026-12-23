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
u8 *append_entity_display_text(void *record_arg, u8 *out)
{
    ActorRecord *record = record_arg;
    const u8 *src;

    if ((dungeon_actor_ring_anchor->flags1C & ACTOR_BLIND) && record->species != 0) {
        src = unseen_actor_name_pointer;
    } else if (record->flags14 & ACTOR_PARTY_MEMBER) {
        src = record->name;
    } else if (record->species == MONSTER_STEALTH && (((EntityRec *)record)->unk_A4 >> 16) != 0) {
        src = unseen_actor_name_pointer;
    } else {
        src = monster_species_table[0][record->species].text_04;
    }
    while (*src != 0) {
        *out++ = *src++;
    }
    return out;
}
