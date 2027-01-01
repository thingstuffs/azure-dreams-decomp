#include "frontend/card/save_image.h"
#include "shared/game_state.h"
#include "common.h"

#include "frontend/libcard/interfaces.h"
#include "frontend/libcard.h"
#include "frontend/libcard/message.h"

/* Fills the save image for a slot: records money, resident mask and building total, marks a dungeon save when mode is
 * 2, and builds the title and icon. */
void card_boot_prepare_save_buffer(CardSaveImage *save, s32 slot_index, s32 mode) {
    GameState *gs = GAME_STATE;
    s16 is_mode_two;

    save->prefix = card_save_header_prefix;
    is_mode_two = (mode == CARD_REQUEST_DUNGEON_SAVE);
    gs->dungeon_save_marker = is_mode_two;
    gs->dungeon_exit_pending = is_mode_two;
    gs->saved_money = gs->town_money;
    gs->saved_flag_mask = card_boot_build_resident_bit_mask();
    gs->saved_building_total = card_boot_sum_slot_lookup_values();
    card_boot_build_save_description(save, slot_index);
    card_boot_store_save_icon_clut_and_frames(save, slot_index);
}
