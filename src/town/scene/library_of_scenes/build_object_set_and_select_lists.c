#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/object.h"
#include "town/scene.h"

/* Builds the object-set table and grouped object-select lists, then reports their counts and the CD-header count. */
void build_object_set_and_select_lists(SceneObjectSet *records, TownSpawnEntry *ost_w, TownSpawnEntry **osel_w)
{
    TownSpawnEntry *p;
    TownSpawnEntry *next;
    TownSpawnEntry **pp;
    PackedResourceEntry *header;
    s32 index;
    s32 bank;
    s32 group;
    s32 previous_group;
    s32 choice;
    s32 cdhd_cnt;
    s32 flags;
    TownBuildingRecord *building;

    index = 0;
    p = ost_w;
    while (records[index].flags != 0) {
        group = (records[index].flags >> OBJECT_SET_GROUP_SHIFT) & OBJECT_SET_GROUP_MASK;
        bank = (records[index].flags >> OBJECT_SET_BANK_SHIFT) & 1;
        building = &town_scene_root->banks[bank][group];
        if (building->marked != 0 || bank != 0) {
            if (records[index].cd_header != 0) {
                town_scene_root->object_set_index = index;
                choice = find_eligible_entry(&records[index]);
                records[index].flags = (records[index].flags & ~OBJECT_SET_CHOICE_MASK) | (choice & OBJECT_SET_CHOICE_MASK);
                next = populate_and_dispatch_entry_records(p, records[index].choices.rows[choice].spawn_entries, records[index].flags, index);
                if (next - 1 != p) {
                    find_masked_record_and_initialize(scene_object_image_data, &records[index]);
                    records[index].object_record = p;
                    p = next;
                }
            } else {
                records[index].object_record = p;
                p = populate_and_dispatch_entry_records(p, records[index].choices.spawn_entries, 0, index);
            }
        }
        index++;
    }

    town_scene_root->services->assert_printf(object_count_trace_format, spawn_entry_count_expression_label,
        ((u8 *)p - (u8 *)ost_w) / sizeof(*p));

    previous_group = 0;
    pp = osel_w - 1;
    for (index = 0; records[index].flags != 0; index++) {
        flags = records[index].flags;
        group = (flags >> OBJECT_SET_GROUP_SHIFT) & OBJECT_SET_GROUP_MASK;
        if (group != previous_group) {
            bank = (flags >> OBJECT_SET_BANK_SHIFT) & 1;
            building = &town_scene_root->banks[bank][group];
            pp++;
            building->position_entry.entry_list = pp;
            *pp = 0;
            previous_group = group;
        }
        if (records[index].object_record != 0 && !((records[index].flags >> OBJECT_SET_HIDDEN_SHIFT) & 1)) {
            *pp++ = records[index].object_record;
            *pp = 0;
        }
    }

    town_scene_root->services->assert_printf(object_count_trace_format, object_select_count_expression_label,
        ((u8 *)pp - (u8 *)osel_w) / sizeof(*pp));

    for (cdhd_cnt = 1, header = scene_object_image_data; header->descriptor != 0; header++) {
        cdhd_cnt++;
    }
    town_scene_root->services->assert_printf(object_count_trace_format, cdhd_count_label, cdhd_cnt);
}
