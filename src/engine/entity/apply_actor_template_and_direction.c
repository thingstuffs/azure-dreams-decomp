#include "common.h"
#include "dungeon/item/actor_target.h"
#include "shared/game_state.h"
#include "engine/entity.h"

typedef struct S_800E3E48
{
    u8 pad00[0x14];
    s32 unk14;
    u8 pad18[0x1C - 0x18];
    s32 unk1C;
    u8 pad20[0x8C - 0x20];
}
S_800E3E48;
extern S_800E3E48 familiar_record_storage[];
extern void copy_entity_record(void *dst, void *src);
/* Copies source template data, updates object direction fields, and sets a flag. */
void apply_actor_template_and_direction(ActorRecord *obj, s16 unused, DungeonItemEntry *source)
{
    int next_direction;
    S_800E3E48 *template_entry;
    s32 direction;
    s32 upper_bits_mask;
    if (source != 0) {
        ActorRecord *pinned_obj;

        template_entry = &familiar_record_storage[source->flags & 0x1F];
        copy_entity_record(obj, template_entry);
        pinned_obj = obj;
        upper_bits_mask = -8;
        obj->flags14 &= upper_bits_mask;
        obj->flags1C &= upper_bits_mask;
        obj->flags14 |= template_entry->unk14 & 7;
        obj->flags1C |= template_entry->unk1C & 7;
        direction = (s16)find_linked_object_slot_index(pinned_obj);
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
                next_direction = direction + 1;
                slot[0x2094 / 2] = next_direction & 7;
                obj->approach_direction = (u8)slot[0x2094 / 2];
            } else {
                obj->approach_direction = (u8)slot[0x2094 / 2];
            }
            obj->ai_mode = (u8)slot[0x2098 / 2];
        }
    }
    obj->flags1C |= 0x20000;
}
