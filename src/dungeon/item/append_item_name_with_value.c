#include "shared/item_ids.h"
#include "shared/actor_status_flags.h"
#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "shared/record_ptrs.h"
#include "shared/entity.h"
#include "dungeon/item.h"
#include "engine/town.h"
#include "dungeon/item/message.h"
#include "dungeon/data.h"

/* Append the item label with applicable affixes and, for kinds that show it, the identified amount. A blind player
 * gets only the generic label. Return the new end. */
u8 *append_item_name_with_value(DungeonItemEntry *item, u8 *buffer) {
    u8 *prefix;
    u8 *suffix;
    s32 amount;
    u8 prefix_kind;
    u8 suffix_kind;
    u8 *format;
    u8 *value_end;
    u8 *out;

    out = buffer;
    if (!(dungeon_player_actor->actor.creature.state_flags & ACTOR_BLIND)) {
        prefix_kind = item->kind;
        prefix = item_type_text_prefixes[prefix_kind];
        if ((prefix != NULL) && ((prefix_kind != ITEM_KIND_SWORD) || (item->subtype < ITEM_HAMMER))) {
            out = expand_text_control_codes(prefix, out);
        }
    }
    out = copy_selected_text_without_terminator(item, out);
    if (!(dungeon_player_actor->actor.creature.state_flags & ACTOR_BLIND)) {
        suffix_kind = item->kind;
        suffix = item_type_text_suffixes[suffix_kind];
        if ((suffix != NULL) && ((suffix_kind != ITEM_KIND_SWORD) || (item->subtype < ITEM_HAMMER))) {
            out = expand_text_control_codes(suffix, out);
        }
        switch (item->kind) {
        case ITEM_KIND_BALL:
            if (!(item->flags & ITEM_UNIDENTIFIED)) {
                format = ball_charge_bracket_text_pointer;
                amount = item->amount;
                *out++ = *format++;
                *out = *format++;
                value_end = format_fullwidth_decimal(amount, out + 1);
                out = value_end;
                *out++ = *format++;
                *out++ = *format++;
            }
            break;
        case ITEM_KIND_COIN:
        case ITEM_KIND_EGG:
        case ITEM_KIND_FAMILIAR:
        case ITEM_KIND_TRAP:
            break;
        default:
            if (!(item->flags & ITEM_UNIDENTIFIED)) {
                amount = item->amount;
                if (amount != 0) {
                    out = append_value_sign(amount, out);
                    if (amount < 0)
                        amount = -amount;
                    out = format_fullwidth_decimal(amount, out);
                }
            }
            break;
        }
    }
    return out;
}
