#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/town_pointees.h"
#include "town/scene/flags.h"
#include "town/scene/object.h"
#include "town/scene.h"
#include "town/data.h"

/* Build object-set records and object-select lists, then report their counts and the CD-header count. */
void build_object_set_and_select_lists_rev_b(TownObjectSet *entries, TownSpawnEntry *ost_w, TownSpawnEntry **osel_w)
{
    TownSpawnEntry *p;
    TownSpawnEntry *next;
    TownSpawnEntry **pp;
    PackedResourceEntry *header;
    TownObjectSet *entry;
    s32 index;
    s32 bank;
    s32 group;
    s32 previous_group;
    s32 choice;
    s32 cdhd_cnt;
    s32 flags;

    index = 0;
    p = ost_w;
    while (entries[index].flags != 0) {
        entry = &entries[index];
        group = (entry->flags >> 24) & 0x3F;
        bank = (entry->flags >> 23) & 1;
        if (town_scene_root->banks[bank][group].marked != 0 || bank != 0) {
            if (entry->cd_header != 0) {
                choice = run_flag_test_callbacks(entry);
                entry->flags = (entry->flags & ~0xFF) | (choice & 0xFF);
                next = copy_records_with_control_bits(p, entry->choices[choice].value, entry->flags, index);
                if (next - 1 != p) {
                    get_or_init_masked_entry(rev_b_keyed_entry_table, entry);
                    entry->object_record = p;
                    p = next;
                }
            } else {
                entry->object_record = p;
                p = copy_records_with_control_bits(p, (TownSpawnEntry *)entry->choices, 0, index);
            }
        }
        index++;
    }

    town_scene_root->services->callback_168(object_count_trace_second_format, object_set_count_expression_second_label,
        ((u8 *)p - (u8 *)ost_w) / sizeof(*p));

    previous_group = 0;
    pp = osel_w - 1;
    if (entries->flags != 0) {
        TownObjectSet *row = entries;

        do {
            flags = row->flags;
            group = (flags >> 24) & 0x3F;
            bank = flags >> 21;
            if (group != previous_group) {
                pp++;
                previous_group = group;
                town_scene_root->banks[(bank & 4) >> 2][group].position_entry.entry_list = pp;
                *pp = 0;
            }
            if (row->object_record != 0 && ((row->flags >> 15) & 1) == 0) {
                *pp++ = row->object_record;
                *pp = 0;
            }
            row++;
        } while (row->flags != 0);
    }

    town_scene_root->services->callback_168(object_count_trace_second_format, object_select_count_expression_second_label,
        ((u8 *)pp - (u8 *)osel_w) / sizeof(*pp));

    for (cdhd_cnt = 1, header = rev_b_object_selection_buffer.headers; header->descriptor != 0; header++) {
        cdhd_cnt++;
    }
    town_scene_root->services->callback_168(object_count_trace_second_format, cdhd_count_second_label, cdhd_cnt);
}
