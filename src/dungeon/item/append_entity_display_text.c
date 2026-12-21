#include "engine/item.h"
#include "shared/monster_ids.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"
#include "dungeon/item/message.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "dungeon/item.h"


typedef struct S_80099734_2 {
    u8 pad_00[0x359C];
    ItemRecord *species; /* monster_species_table[0] */
} S_80099734_2;   /* table_page in append_entity_display_text */

#include "shared/dungeon_floor.h"
#include "shared/object_node.h"

/* Copies the selected record text without its terminator and returns the output end. */
u8 *append_entity_display_text(void *record_arg, u8 *out)
{
    EntityRec *record = record_arg;
    const u8 *src;
    s32 text_index;
    S_80099734_2 *table_page;
    u8 ch;
    do {
        if ((dungeon_actor_ring_anchor->flags1C & ACTOR_BLIND) &&
            (((u32)record->unk_10 >> 24) != 0)) {
            src = unseen_actor_name_pointer;
        } else if (record->flags14 & ACTOR_PARTY_MEMBER) {
            src = (u8 *)record + 0x34;
        } else {
            text_index = ((u32)record->unk_10 >> 24);
            if (text_index == MONSTER_STEALTH) {
                if ((record->unk_A4 >> 16) != 0) {
                    src = unseen_actor_name_pointer;
                    break;
                }
                /* BYTES: Naming the species table changes the text lookup (B20-219a). */
                table_page = (S_80099734_2 *)0x80070000;
            } else {
                /* BYTES: Naming the species table changes the text lookup (B20-219a). */
                table_page = (S_80099734_2 *)0x80070000;
            }
            src = (const u8 *)table_page->species[text_index].text_04;
        }
    } while (0);
    ch = *src;
    if (ch != 0) {
        do {
            src++;
            *out = ch;
            ch = *src;
            out++;
        } while (ch != 0);
    }
    return out;
}
