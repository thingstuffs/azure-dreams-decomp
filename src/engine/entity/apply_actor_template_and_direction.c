#include "common.h"
#include "dungeon/item/actor_target.h"
#include "shared/game_state.h"
#include "engine/entity.h"
#include "dungeon/player/familiar_record.h"
#include "shared/actor_status_flags.h"

extern void copy_entity_record(void *dst, void *src);
/* Copies source template data, updates object direction fields, and sets a flag. */
void apply_actor_template_and_direction(ActorRecord *actor, s16 unused, DungeonItemEntry *item)
{
    D_800E3E48_Entry *template_entry;
    s32 direction;
    s32 upper_bits_mask;
    if (item != 0) {
        template_entry = &familiar_record_storage[item->flags & 0x1F];
        copy_entity_record(actor, template_entry);
        upper_bits_mask = -8;
        actor->flags14 &= upper_bits_mask;
        actor->flags1C &= upper_bits_mask;
        actor->flags14 |= template_entry->flags14 & 7;
        actor->flags1C |= template_entry->flags1C & 7;
        direction = (s16)find_linked_object_slot_index(actor);
        if (direction >= 0) {
            u16 *other_direction = &GAME_STATE->familiar_direction[0];
            u16 *slot;

            /* Bias the base by the slot. The two displacements select familiar_direction and familiar_ai_mode. */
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
