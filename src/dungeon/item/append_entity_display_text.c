#include "shared/monster_ids.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"
#include "dungeon/item/message.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "dungeon/item.h"


typedef struct S_80099734_2 {
    u8 pad_00[0x359C];
    struct S_80099734_3 *unk_359C;
} S_80099734_2;   /* table_page in append_entity_display_text */

/* One 20-byte entry of the table that the page holds at +0x359C, indexed by the record's type byte. */
typedef struct S_80099734_3 {
    u8 pad_00[0x4];
    u8 * unk_04;
    u8 pad_08[0xC];
} S_80099734_3;


#include "shared/dungeon_floor.h"
#include "shared/object_node.h"

/* Copies the selected record text without its terminator and returns the output end. */
u8 *append_entity_display_text(void *record_arg, u8 *out)
{
    EntityRec *record = record_arg;
    u8 *src;
    s32 text_index;
    S_80099734_2 *table_page;
    u8 ch;
    do {

        if ((dungeon_actor_ring_anchor->flags1C & ACTOR_BLIND) &&
            ((*((u8 *)&record->unk_10 + 3)) != 0)) {
            src = (u8 *)unseen_actor_name_pointer;
        } else if (record->flags14 & ACTOR_PARTY_MEMBER) {
            src = (u8 *)record + 0x34;
        } else {
            text_index = (*((u8 *)&record->unk_10 + 3));
            if (text_index == MONSTER_STEALTH) {
                if ((*(s16 *)((u8 *)&record->unk_A4 + 2)) != 0) {
                    src = (u8 *)unseen_actor_name_pointer;
                    break;
                }
                table_page = (S_80099734_2 *)0x80070000;
            } else {
                table_page = (S_80099734_2 *)0x80070000;
            }
            src = table_page->unk_359C[text_index].unk_04;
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
