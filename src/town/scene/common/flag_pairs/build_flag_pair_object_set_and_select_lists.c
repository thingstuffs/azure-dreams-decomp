#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/town_pointees.h"
#include "town/scene/flags.h"
#include "town/scene/object.h"
#include "town/scene.h"
#include "town/data.h"

/* Copy the selected spawns and report how many entries they take, list ends included, before grouping visible spawn
 * lists by building. Then report the selection buffer position and the CD header count including the terminator. */
void build_flag_pair_object_set_and_select_lists(FlagPairObjectSet *entries, TownSpawnEntry *ost_w,
                                                 TownSpawnEntry **osel_w) {
    TownSpawnEntry *spawn_cursor;
    TownSpawnEntry *next;
    TownSpawnEntry **list_cursor;
    PackedResourceEntry *header;
    FlagPairObjectSet *entry;
    s32 index;
    s32 bank;
    s32 group;
    s32 previous_group;
    s32 choice;
    s32 cdhd_cnt;
    s32 flags;

    index = 0;
    spawn_cursor = ost_w;
    while (entries[index].flags != 0) {
        entry = &entries[index];
        group = (entry->flags >> OBJECT_SET_GROUP_SHIFT) & OBJECT_SET_GROUP_MASK;
        bank = (entry->flags >> OBJECT_SET_BANK_SHIFT) & 1;
        if (town_scene_root->banks[bank][group].referenced_by_lot != 0 || bank != 0) {
            if (entry->cd_header != NULL) {
                choice = find_first_zero_choice_predicate(entry);
                entry->flags = (entry->flags & ~OBJECT_SET_CHOICE_MASK) | (choice & OBJECT_SET_CHOICE_MASK);
                next = copy_records_with_control_bits(spawn_cursor, entry->choices.rows[choice].spawn_entries,
                                                      entry->flags, index);
                if (next - 1 != spawn_cursor) {
                    get_or_init_masked_entry(rev_b_keyed_entry_table, entry);
                    entry->object_record = spawn_cursor;
                    spawn_cursor = next;
                }
            } else {
                entry->object_record = spawn_cursor;
                spawn_cursor = copy_records_with_control_bits(spawn_cursor, entry->choices.spawn_entries, 0, index);
            }
        }
        index++;
    }

    town_scene_root->services->assert_printf(object_count_trace_second_format,
                                             spawn_entry_count_expression_second_label,
                                             ((u8 *)spawn_cursor - (u8 *)ost_w) / sizeof(*spawn_cursor));

    previous_group = 0;
    list_cursor = osel_w - 1;
    if (entries->flags != 0) {
        FlagPairObjectSet *row = entries;

        do {
            flags = row->flags;
            group = (flags >> OBJECT_SET_GROUP_SHIFT) & OBJECT_SET_GROUP_MASK;
            if (group != previous_group) {
                bank = (flags >> OBJECT_SET_BANK_SHIFT) & 1;
                list_cursor++;
                previous_group = group;
                town_scene_root->banks[bank][group].position_entry.entry_list = list_cursor;
                *list_cursor = NULL;
            }
            if (row->object_record != NULL && ((row->flags >> OBJECT_SET_HIDDEN_SHIFT) & 1) == 0) {
                *list_cursor++ = row->object_record;
                *list_cursor = NULL;
            }
            row++;
        } while (row->flags != 0);
    }

    town_scene_root->services->assert_printf(object_count_trace_second_format,
                                             object_select_count_expression_second_label,
                                             ((u8 *)list_cursor - (u8 *)osel_w) / sizeof(*list_cursor));

    for (cdhd_cnt = 1, header = rev_b_object_selection_buffer.headers; header->descriptor != NULL; header++) {
        cdhd_cnt++;
    }
    town_scene_root->services->assert_printf(object_count_trace_second_format, cdhd_count_second_label, cdhd_cnt);
}
