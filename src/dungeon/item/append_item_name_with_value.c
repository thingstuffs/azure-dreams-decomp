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


/* Appends the item's name to buffer, with its affixes and, for kinds that show one, its identified amount; a blind
 * player gets the bare name. Returns the new end. */
u8 *append_item_name_with_value(DungeonItemEntry *item, u8 *buffer) {
    u8 *prefix_id;
    u8 *suffix_id;
    s32 value;
    u8 prefix_kind;
    u8 suffix_kind;
    u8 *format;
    u8 *value_end;
    u8 *out;

    out = buffer;
    if (!(dungeon_player_actor->creature.state_flags & ACTOR_BLIND)) {
        prefix_kind = item->kind;
        prefix_id = item_type_text_prefixes[prefix_kind];
        if ((prefix_id != 0) && ((prefix_kind != ITEM_KIND_SWORD) || (item->subtype < ITEM_HAMMER))) {
            out = expand_text_control_codes(prefix_id, out);
        }
    }
    out = copy_selected_text_without_terminator(item, out);
    if (!(dungeon_player_actor->creature.state_flags & ACTOR_BLIND)) {
        suffix_kind = item->kind;
        suffix_id = item_type_text_suffixes[suffix_kind];
        if ((suffix_id != 0) && ((suffix_kind != ITEM_KIND_SWORD) || (item->subtype < ITEM_HAMMER))) {
            out = expand_text_control_codes(suffix_id, out);
        }
        switch (item->kind) {
        case ITEM_KIND_BALL:
            if (!(item->flags & ITEM_UNIDENTIFIED)) {
                format = ball_charge_bracket_text_pointer;
                value = item->amount;
                *out++ = *format++;
                *out = *format++;
                value_end = format_fullwidth_decimal(value, out + 1);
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
                value = item->amount;
                if (value != 0) {
                    out = append_value_sign(value, out);
                    if (value < 0)
                        value = -value;
                    out = format_fullwidth_decimal(value, out);
                }
            }
            break;
        }
    }
    return out;
}
