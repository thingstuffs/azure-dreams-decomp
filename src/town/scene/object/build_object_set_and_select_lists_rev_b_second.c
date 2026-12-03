#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/town_pointees.h"
#include "town/scene/flags.h"
#include "town/scene/object.h"
#include "town/scene.h"






typedef struct S_800168B4_3 {
    u8 pad_00[0x4];
    s32 unk_04;
} S_800168B4_3;


typedef struct TownBucket {
    u8 pad_0[0x18];
    s32 *out;
    u8 pad_1c[4];
} TownBucket;


extern u8 D_80016F88[];

/* Build object-set records and object-select lists, then report their counts and the CD-header count. */
void build_object_set_and_select_lists_rev_b(TownObjectSet *entries, void *ost_w, s32 *osel_w)
{
    u8 *p;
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
                    u8 *next_record;

                    entry->flags = choice_flags;
                    next_record = copy_records_with_control_bits(
                        p,
                        entry->choices[choice_index].value,
                        choice_flags, entry_index);
                    if ((next_record - 0x14) != p) {
                        get_or_init_masked_entry(&rev_b_keyed_entry_table, entry);
                        entry->object_record = (TownSpawnEntry *)p;
                        p = next_record;
                    }
                } else {
                    entry->object_record = (TownSpawnEntry *)p;
                    p = copy_records_with_control_bits(
                        p, (u8 *)entry->choices, 0, entry_index);
                }
            }
            entry_index++;
        } while (entries[entry_index].flags != 0);
    }

    town_scene_root->services->callback_168(
        object_count_trace_second_format, object_set_count_expression_second_label, (u32)((unsigned long)p - (unsigned long)ost_w) / 20U);

    {
        s32 bucket_id = 0;
        s32 *pp = osel_w - 1;

        if (entries->flags != 0) {
            TownObjectSet *entry = entries;

            do {
                s32 flags_or_link = entry->flags;

                bucket_bits = (flags_or_link >> 24) & 0x3F;
                bank_bits = flags_or_link >> 21;

                if (bucket_bits != bucket_id) {
                    s32 **bucket_banks;
                    s32 *bucket_base;

                    pp++;
                    bucket_id = bucket_bits;
                    bucket_banks = town_scene_root->unk_30;
                    bucket_base = bucket_banks[(bank_bits & 4) >> 2];
                    ((TownBucket *)bucket_base)[bucket_id].out = pp;
                    *pp = 0;
                }
                flags_or_link = (long)entry->object_record;
                if ((flags_or_link != 0) &&
                    (((entry->flags >> 15) & 1) == 0)) {
                    *pp = flags_or_link;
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
        u8 *cd_header;
        s32 cdhd_cnt;

        if (has_cd_headers != 0) {
            cd_header = D_80016F88 + 0x40;
            cdhd_cnt = 1;
        } else {
            cd_header = &D_80016F88[0x40];
            cdhd_cnt = 1;
        }
        if (has_cd_headers != 0) {
            do {
                cd_header += 8;
                cdhd_cnt++;
            } while (((S_800168B4_3 *)cd_header)->unk_04 != 0);
        }

        town_scene_root->services->callback_168(
            object_count_trace_second_format, cdhd_count_second_label, cdhd_cnt);
    }
}
