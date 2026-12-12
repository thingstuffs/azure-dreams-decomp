#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/object.h"
#include "town/scene.h"

typedef s32 (*TownCallback)(void *, void *, s32);

struct MaskedSceneRecord;
extern struct MaskedSceneRecord *find_masked_record_and_initialize(void *, void *);

/* Builds the object-set table and grouped object-select lists, then reports their counts and the CD-header count. */
void build_object_set_and_select_lists(TownObjectSet *records, TownSpawnEntry *ost_w, TownSpawnEntry **osel_w)
{
    register TownCdHeaderEntry *cd_header_entry;
    TownSpawnEntry **pp;
    s32 bank_bits;
    s32 group_bits;
    register s32 group_id;
    s32 updated_flags;
    s32 flag_bits;
    s32 variant_index;
    register s32 record_flags;
    TownSpawnEntry *entry_address;
    s32 group_offset;
    register s32 previous_group;
    s32 cdhd_cnt;
    register s32 record_index;
    TownObjectSet *record;
    TownObjectSet *direct_record;
    register TownSpawnGroup *group_data;
    register TownObjectSet *lookup_entry;
    register void *groups;
    register TownResidentPage *data_page;
    register TownResidentPage *list_page;
    register TownServiceTable *callbacks;
    TownCallback report_count;
    /* Each bank temporary holds the slot address before loading the bank. */
    void *group_bank;
    TownSpawnGroup *group_entry;

    {
        TownSpawnEntry *next_object_set;
        TownSpawnEntry *p;

        record_index = 0;
        p = ost_w;
        if (records->flags != 0) {
            data_page = (TownResidentPage *)0x80010000;
            do {
                flag_bits = records[record_index].flags;
                group_bits = flag_bits >> 0x13;
                flag_bits = flag_bits >> 0x17;
                bank_bits = flag_bits & 1;
                group_entry = data_page->scene_root->unk_30;
                group_bank = (void *)(bank_bits * 4);
                group_bank = (void *)((u32)group_bank + (u32)group_entry);
                group_entry = (void *)(group_bits & 0x7E0);
                group_bank = *(TownSpawnGroup **)group_bank;
                group_entry = (void *)((u32)group_entry + (u32)group_bank);
                if (group_entry->marked != 0 || bank_bits != 0) {
                    record = (TownObjectSet *)((u32)(record_index * 0x1C) + (unsigned long)records);
                    if (record->cd_header != 0) {
                        data_page->scene_root->unk_14 = record_index;
                        variant_index = find_eligible_entry(record, group_bits);
                        updated_flags = (record->flags & ~0xFF) |
                                   (variant_index & 0xFF);
                        record->flags = updated_flags;
                        next_object_set = populate_and_dispatch_entry_records(p,
                              record->choices[variant_index].value,
                              updated_flags, record_index);
                        if ((next_object_set - 1) != p) {
                            find_masked_record_and_initialize(scene_object_image_data, record);
                            record->object_record = p;
                            p = next_object_set;
                        }
                    } else {
                        direct_record = (TownObjectSet *)((u32)(record_index * 0x1C) +
                                                 (unsigned long)records);
                        direct_record->object_record = p;
                        p = populate_and_dispatch_entry_records(p,
                            direct_record->choices, 0, record_index);
                    }
                }
                record_index += 1;
            } while (records[record_index].flags != 0);
        }

        callbacks = town_scene_root->services;
        (*(TownCallback *)((u8 *)callbacks + 0x168))
        (object_count_trace_format, object_set_count_expression_label,
            (u32)((u8 *)p - (u8 *)ost_w) / 20);
    }

    previous_group = 0;
    pp = osel_w - 1;
    record_index = previous_group;
    if (records->flags != 0) {
        list_page = (TownResidentPage *)0x80010000;
        do {
            record_flags = records[record_index].flags;
            flag_bits = record_flags >> 0x18;
            group_id = flag_bits & 0x3F;
            if (group_id != previous_group) {
                bank_bits = record_flags >> 0x15;
                group_data = list_page->scene_root->unk_30;
                flag_bits = bank_bits & 4;
                groups = (void *)((u32)flag_bits + (unsigned long)group_data);
                group_offset = group_id << 5;
                groups = *(TownSpawnGroup **)groups;
                group_data = (void *)((u32)group_offset + (unsigned long)groups);
                pp += 1;
                group_data->rectangle.entry_list = pp;
                *pp = 0;
                previous_group = group_id;
            }
            lookup_entry = (void *)((u32)(record_index * 0x1C) + (unsigned long)records);
            entry_address = lookup_entry->object_record;
            if ((entry_address != 0) &&
                !((lookup_entry->flags >> 0xF) & 1)) {
                *pp = entry_address;
                pp += 1;
                *pp = 0;
            }
            record_index += 1;
        } while (records[record_index].flags != 0);
    }

    town_scene_root->services->callback_168
    (object_count_trace_format, object_select_count_expression_label, ((u32)pp - (u32)osel_w) >> 2);

    cd_header_entry = scene_object_image_data;
    cdhd_cnt = 1;
    if (cd_header_entry->header_address != 0) {
        do {
            cd_header_entry++;
            cdhd_cnt += 1;
        } while (cd_header_entry->header_address != 0);
    }
    report_count =
        ((TownCallback)town_scene_root->services->callback_168);
    report_count(object_count_trace_format, cdhd_count_label, cdhd_cnt);
}
