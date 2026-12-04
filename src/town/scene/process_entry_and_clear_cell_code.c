#include "common.h"
#include "town/scene/mode_data.h"
#include "town/scene.h"
#include "shared/record_ptrs.h"

typedef struct S_8001640C_0 {
    void * unk_00;
} S_8001640C_0;   /* page in process_entry_and_clear_cell_code */

typedef struct S_8001640C_1 {
    u8 pad_00[0x8];
    s32 unk_08;
    u8 pad_0C[0x34];
    s32 unk_40;
} S_8001640C_1;   /* ((S_8001640C_0 *)page)->unk_00 in process_entry_and_clear_cell_code */

typedef struct S_8001640C_2 {
    u8 pad_00[0x4];
    u8 unk_04;
} S_8001640C_2;   /* (((S_8001640C_1 *)(((S_8001640C_0 *)page)->unk_00))->unk_08 * 8) +
            ((S_8001640C_1 *)(((S_8001640C_0 *)page)->unk_00))->unk_40 in process_entry_and_clear_cell_code */

typedef struct S_8001640C_3 {
    u8 pad_00[0x4];
    s8 unk_04;
} S_8001640C_3;   /* (((S_8001640C_1 *)(((S_8001640C_0 *)page)->unk_00))->unk_08 * 8) +
                ((S_8001640C_1 *)(((S_8001640C_0 *)page)->unk_00))->unk_40 in process_entry_and_clear_cell_code */




/* Publishes the selected entry byte and clears it if process_checked_entry returns nonzero. */
s32 process_entry_and_clear_cell_code(TownObjectSet *context, s32 entry_index) {
    S_8001640C_0 *pageSlot;
    s32 handlerResult;

    pageSlot = (S_8001640C_0 *)((s8 *)(&town_scene_root));
    scene_cell_dispatch_code = ((S_8001640C_2 *)((((S_8001640C_1 *)(pageSlot->unk_00))->unk_08 * 8) +
            ((S_8001640C_1 *)(pageSlot->unk_00))->unk_40))->unk_04;
    handlerResult = process_checked_entry(context, entry_index);
    if (handlerResult != 0) {
        ((S_8001640C_3 *)((((S_8001640C_1 *)(pageSlot->unk_00))->unk_08 * 8) +
                ((S_8001640C_1 *)(pageSlot->unk_00))->unk_40))->unk_04 = 0;
    }
    return handlerResult;
}
