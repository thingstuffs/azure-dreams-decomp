#include "town/scene/entry_flag_queries.h"
#include "common.h"
#include "shared/town_root.h"
#include "shared/record_ptrs.h"
#include "town/scene/flags.h"
#include "town/player/state.h"


typedef struct S_8001C7A0_1 {
    u8 pad_00[0x10];
    void * unk_10;
} S_8001C7A0_1;   /* owner in select_record_by_four_flags */


typedef struct {
    u8 flags[4];
    s32 next;
} TownRecord;

extern TownRecord home_flag_pattern_records[];

/* Selects the first record matching all four flag checks, or the default data. */
void select_record_by_four_flags(void)
{
    if (home_flag_pattern_records[0].next != 0) {
        s16 *check_values = D_80018740;
        s32 ri = 0;
        TownRecord *record;
        s16 *check_value;
        s32 flag_index;

        do {
            record = &home_flag_pattern_records[ri];
            flag_index = 0;
            check_value = check_values;

            do {
                if ((record->flags[flag_index] != 0) != (get_script_flag_mask(*check_value) != 0)) {
                    break;
                }
                flag_index++;
                check_value++;
            } while (flag_index < 4);

            if (flag_index == 4) {
                Rec_D_80016000 *root = (void *)town_scene_root;
                TownPositionState *owner = root->position;

                owner->script_var_4 = record->next;
                return;
            }
            ri++;
        } while (home_flag_pattern_records[ri].next != 0);
    }

    {
        Rec_D_80016000 *root = (void *)town_scene_root;
        TownPositionState *owner = root->position;

        ((S_8001C7A0_1 *)owner)->unk_10 = D_80018748;
    }
}

