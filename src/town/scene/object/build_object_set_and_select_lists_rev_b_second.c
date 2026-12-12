#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/town_pointees.h"
#include "town/scene/flags.h"
#include "town/scene/object.h"
#include "town/scene.h"

/* Build object-set records and object-select lists, then report their counts and the CD-header count. */
void build_object_set_and_select_lists_rev_b(TownObjectSet *entries, TownSpawnEntry *ost_w, TownSpawnEntry **osel_w)
{
    TownSpawnEntry *p;
    s32 entry_index;
    s32 bucket_bits;
    s32 bank_bits;

    entry_index = 0;
    p = ost_w;
    if (entries->flags != 0) {
        TownObjectSet *entry = entries;

        do {
            s32 flags;
            entry = &entries[entry_index];
            flags = entry->flags;

            bucket_bits = flags >> 19;
            bank_bits = (flags >> 23) & 1;
            if ((((TownResourceGroupView *)((bucket_bits & 0x7E0) +
                          *((s32 *)((u8 *)(town_scene_root->unk_30) +
                                    (bank_bits * 4)))))->unk_0A != 0) ||
                (bank_bits != 0)) {
                if (entry->cd_header != 0) {
                    s32 choice_index = run_flag_test_callbacks(entry);
                    s32 choice_flags =
                        (entry->flags & ~0xFF) | (choice_index & 0xFF);
                    TownSpawnEntry *next_record;

                    entry->flags = choice_flags;
                    next_record = copy_records_with_control_bits(
                        p,
                        entry->choices[choice_index].value,
                        choice_flags, entry_index);
                    if ((next_record - 1) != p) {
                        get_or_init_masked_entry(&rev_b_keyed_entry_table, entry);
                        entry->object_record = p;
                        p = next_record;
                    }
                } else {
                    entry->object_record = p;
                    p = copy_records_with_control_bits(
                        p, (TownSpawnEntry *)entry->choices, 0, entry_index);
                }
            }
            entry_index++;
        } while (entries[entry_index].flags != 0);
    }

    town_scene_root->services->callback_168(
        object_count_trace_second_format, object_set_count_expression_second_label, (u32)((unsigned long)p - (unsigned long)ost_w) / 20U);

    {
        s32 bucket_id = 0;
        TownSpawnEntry **pp = osel_w - 1;

        if (entries->flags != 0) {
            TownObjectSet *entry = entries;

            do {
                s32 record_flags = entry->flags;
                TownSpawnEntry *object_record;

                bucket_bits = (record_flags >> 24) & 0x3F;
                bank_bits = record_flags >> 21;

                if (bucket_bits != bucket_id) {
                    TownSpawnGroup **bucket_banks;
                    TownSpawnGroup *bucket_base;

                    pp++;
                    bucket_id = bucket_bits;
                    bucket_banks = town_scene_root->unk_30;
                    bucket_base = bucket_banks[(bank_bits & 4) >> 2];
                    bucket_base[bucket_id].rectangle.entry_list = pp;
                    *pp = 0;
                }
                object_record = entry->object_record;
                if ((object_record != 0) &&
                    (((entry->flags >> 15) & 1) == 0)) {
                    *pp = object_record;
                    pp++;
                    *pp = 0;
                }
                entry++;
            } while (entry->flags != 0);
        }

        town_scene_root->services->callback_168(
            object_count_trace_second_format, object_select_count_expression_second_label,
            ((u32)pp - (u32)osel_w) >> 2);
    }

    {
        s32 has_cd_headers = D_80016FCC;
        TownCdHeaderEntry *cd_header;
        s32 cdhd_cnt;

        if (has_cd_headers != 0) {
            cd_header = D_80016F88.headers;
            cdhd_cnt = 1;
        } else {
            cd_header = D_80016F88.headers;
            cdhd_cnt = 1;
        }
        if (has_cd_headers != 0) {
            do {
                cd_header++;
                cdhd_cnt++;
            } while (cd_header->header_address != 0);
        }

        town_scene_root->services->callback_168(
            object_count_trace_second_format, cdhd_count_second_label, cdhd_cnt);
    }
}
