#include "town/scene/entry_flag_queries.h"
#include "town/scene/flags/home_pattern_data.h"
#include "common.h"
#include "town/map/variant_data.h"
#include "shared/record_ptrs.h"
#include "town/scene/flags.h"
#include "shared/town_root.h"
#include "town/player/state.h"

typedef void (*UseFunc)(s16, s8);

/* Applies selected values to entries whose condition checks match their flags. */
void apply_selected_values_for_matching_flags(void) {
    s8 *selected_values;
    TownSpawnEntry *entry;
    s8 *selected;
    s16 *value_id;
    s32 entry_index;
    s8 **table;
    s32 entry_offset;
    s32 next_flags;
    TownSpawnEntry **entry_page;
    TownResidentPage *root_page;
    s32 condition_result;
    Rec_D_80016000 *context;
    TownServiceTable *callbacks;
    UseFunc apply_value;

    context = town_scene_root;
    table = scene_flag_matched_value_tables;
    selected_values = table[context->services->callback_2D4(0)];
    entry_index = 0;
    /* The list pointer is at 0x80018A1C, loaded relative to the next page. */
    entry_page = (TownSpawnEntry **)0x80020000;
    if ((entry_page[-0x1D79]->flags & 0xC0) != 0x80) {
        entry_offset = entry_index;
        value_id = scene_flag_matched_value_ids;
        do {
            do {
                entry = (TownSpawnEntry *)(entry_offset + (s32)entry_page[-0x1D79]);
                if (!(entry->flags & 1)) {
                    condition_result = get_script_flag_mask((u16)entry->bitmap_bit);
                    if (condition_result == 0) {
                        break;
                    }
                    root_page = (TownResidentPage *)0x80010000;
                    selected = selected_values + entry_index;
                } else {
                    next_flags = get_script_flag_mask((u16)entry->bitmap_bit);
                    if (next_flags == 1) {
                        break;
                    }
                    root_page = (TownResidentPage *)0x80010000;
                    selected = selected_values + entry_index;
                }
                context = root_page->scene_root;
                callbacks = context->services;
                apply_value = *(UseFunc *)((s8 *)callbacks + 0x304);
                apply_value(*value_id, *selected);

            } while (0);
            entry_offset += sizeof(*entry);
            value_id++;
            entry_index++;
            entry_page = (TownSpawnEntry **)0x80020000;
            next_flags = ((TownSpawnEntry *)(entry_offset + (s32)entry_page[-0x1D79]))->flags;
        } while ((next_flags & 0xC0) != 0x80);
    }
}
