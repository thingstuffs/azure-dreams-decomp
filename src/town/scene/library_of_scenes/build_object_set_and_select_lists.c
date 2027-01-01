#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/object.h"
#include "town/scene.h"

/* Build spawns from the object sets and report how many entries they take, list ends included, before grouping
 * visible spawn lists by building. Then report the selection buffer position and the CD header count including the
 * terminator. */
void build_object_set_and_select_lists(SceneObjectSet *records, TownSpawnEntry *ost_w, TownSpawnEntry **osel_w) {
    TownSpawnEntry *spawn_cursor;
    TownSpawnEntry *next;
    TownSpawnEntry **list_cursor;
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
    spawn_cursor = ost_w;
    while (records[index].flags != 0) {
        group = (records[index].flags >> OBJECT_SET_GROUP_SHIFT) & OBJECT_SET_GROUP_MASK;
        bank = (records[index].flags >> OBJECT_SET_BANK_SHIFT) & 1;
        building = &town_scene_root->banks[bank][group];
        if (building->referenced_by_lot != 0 || bank != 0) {
            if (records[index].cd_header != NULL) {
                town_scene_root->object_set_index = index;
                choice = find_eligible_entry(&records[index]);
                records[index].flags =
                    (records[index].flags & ~OBJECT_SET_CHOICE_MASK) | (choice & OBJECT_SET_CHOICE_MASK);
                next = populate_and_dispatch_entry_records(
                    spawn_cursor, records[index].choices.rows[choice].spawn_entries, records[index].flags, index);
                if (next - 1 != spawn_cursor) {
                    find_masked_record_and_initialize(scene_object_image_data, &records[index]);
                    records[index].object_record = spawn_cursor;
                    spawn_cursor = next;
                }
            } else {
                records[index].object_record = spawn_cursor;
                spawn_cursor =
                    populate_and_dispatch_entry_records(spawn_cursor, records[index].choices.spawn_entries, 0, index);
            }
        }
        index++;
    }

    town_scene_root->services->assert_printf(object_count_trace_format, spawn_entry_count_expression_label,
                                             ((u8 *)spawn_cursor - (u8 *)ost_w) / sizeof(*spawn_cursor));

    previous_group = 0;
    list_cursor = osel_w - 1;
    for (index = 0; records[index].flags != 0; index++) {
        flags = records[index].flags;
        group = (flags >> OBJECT_SET_GROUP_SHIFT) & OBJECT_SET_GROUP_MASK;
        if (group != previous_group) {
            bank = (flags >> OBJECT_SET_BANK_SHIFT) & 1;
            building = &town_scene_root->banks[bank][group];
            list_cursor++;
            building->position_entry.entry_list = list_cursor;
            *list_cursor = NULL;
            previous_group = group;
        }
        if (records[index].object_record != NULL && !((records[index].flags >> OBJECT_SET_HIDDEN_SHIFT) & 1)) {
            *list_cursor++ = records[index].object_record;
            *list_cursor = NULL;
        }
    }

    town_scene_root->services->assert_printf(object_count_trace_format, object_select_count_expression_label,
                                             ((u8 *)list_cursor - (u8 *)osel_w) / sizeof(*list_cursor));

    for (cdhd_cnt = 1, header = scene_object_image_data; header->descriptor != NULL; header++) {
        cdhd_cnt++;
    }
    town_scene_root->services->assert_printf(object_count_trace_format, cdhd_count_label, cdhd_cnt);
}
