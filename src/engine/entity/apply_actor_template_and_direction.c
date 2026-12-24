#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "dungeon/item/actor_target.h"
#include "shared/game_state.h"
#include "engine/entity.h"
#include "dungeon/player/familiar_record.h"
#include "shared/actor_status_flags.h"

/* Copies source template data, updates object direction fields, and sets a flag. */
void apply_actor_template_and_direction(ActorRecord *actor, s16 unused, DungeonItemEntry *item)
{
    FamiliarRecord *template_entry;
    s32 direction;
    s32 upper_bits_mask;
    if (item != 0) {
        template_entry = &familiar_record_storage[item->flags & FAMILIAR_RECORD_MASK];
        copy_entity_record(actor, (ActorRecord *)template_entry);
        upper_bits_mask = ~ACTOR_ELEMENT_MASK;
        actor->flags14 &= upper_bits_mask;
        actor->flags1C &= upper_bits_mask;
        actor->flags14 |= template_entry->flags14 & 7;
        actor->flags1C |= template_entry->flags1C & 7;
        direction = find_linked_object_slot_index(actor);
        if (direction >= 0) {
            u16 *other_direction = &GAME_STATE->familiar_direction[0];
            u16 *slot;

            /* BYTES: The base is moved by the slot once; the two displacements select familiar_direction and familiar_ai_mode. */
            slot = (u16 *)GAME_STATE;
            slot += direction;
            if (direction == 0) {
                other_direction = &GAME_STATE->familiar_direction[1];
            }
            direction = slot[0x2094 / 2];
            if (direction == *other_direction) {
                slot[0x2094 / 2] = (direction + 1) & 7;
                actor->approach_direction = slot[0x2094 / 2];
            } else {
                actor->approach_direction = slot[0x2094 / 2];
            }
            actor->ai_mode = slot[0x2098 / 2];
        }
    }
    actor->flags1C |= ACTOR_PLAYER_AWARE;
}
