#include "common.h"
#include "shared/record_ptrs.h"
#include "dungeon/menu/state.h"

typedef struct S_800DC988_0 {
    u8 pad_00[0x20];
    s32 unk_20;
} S_800DC988_0;   /* arg0 in invalidate_hud_cache */


typedef struct S_800DC988_2 {
    u8 pad_00[0x11];
    u8 unk_11;
    u8 pad_12[0x16];
    u8 unk_28;
    u8 unk_29;
    u8 pad_2A[0xD2];
    s32 unk_FC;
} S_800DC988_2;   /* data in invalidate_hud_cache */


#include "shared/dungeon_floor.h"

/* Initializes state with complemented global values and updates it until completion. */
#include "dungeon/menu/object_table_initialization_g00375.h"

void slide_menu_cursor_to_index(DungeonMenuSetupBody *state);
void update_state_activity_flags(DungeonMenuSetupBody *record);

void invalidate_hud_cache(void *context) {
    s16 global_value = current_dungeon_floor;
    S_800DC988_2 *source_data = primary_actor_record;
    DungeonMenuSetupBody *state;

    ((S_800DC988_0 *)context)->unk_20 = ~global_value;
    state = NODE_BODY(context);
    state->unk_04 = ~source_data->unk_FC;
    state->unk_10 = ~source_data->unk_28;
    state->unk_14 = ~source_data->unk_29;
    state->unk_30 = ~source_data->unk_11;
    update_state_activity_flags(state);
    do {
        slide_menu_cursor_to_index(state);
    } while (state->unk_58 != 0);
}
