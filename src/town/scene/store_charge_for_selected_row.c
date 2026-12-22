#include "common.h"
#include "town/scene/state_data.h"
#include "shared/record_ptrs.h"
#include "town/scene.h"
#include "shared/town_root.h"
#include "town/data.h"


/* Call the handler with the current kind and store its result in the current slot and global. */
s32 store_charge_for_selected_row(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3) {
    u8 request[2];
    TownProgressEntry *slot; /* this scene's charge entry: the charge in value, the row in event_index */
    s32 handler_result;
    u8 kind;

    slot = town_scene_root->event_data + town_scene_root->entry_index;
    kind = (u8)selected_scene_row_index;
    request[1] = 0x19;
    request[0] = kind;
    slot->event_index = kind;
    handler_result = town_scene_root->services->get_item_buy_money(request);
    scene_charge = handler_result;
    slot->value = handler_result;
    return handler_result;
}

/* MECHANISM
 * - GLOBAL DECL FORM: D_80016000 as `extern s8 D_80016000[]` deref'd twice as
 *   *(s8**)D_80016000 gives retail's single held `lui $a1,0x8001` + two
 *   `lw 0x6000($a1)`; the intervening `sb 6($s0)` store kills the CSE, which
 *   is exactly why retail reloads. The handler receives the low byte of the selected row.
 * - STATEMENT ORDER IS THE LEVER: computing `slot` BEFORE `kind = D_80019B8C`
 *   puts %hi(D_80016000) in $a1 ahead of %hi(D_80019B8C) and lets gcc color the
 *   D_80019B8C hi-base and the lbu destination onto the same $a0 (retail words
 *   0/1/3). The reverse order costs a third lui register ($v1) and swaps them.
 * - FRAME: two sibling u8 stack bytes as a u8[2] passed by address gives the
 *   0x20 frame (16 arg + 8 local + ra/s0) and `addiu $a0,$sp,0x10` in the jalr
 *   delay slot; a wrapper struct would not.
 */
