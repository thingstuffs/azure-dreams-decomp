#include "main.h"
#include "dungeon/system.h"
#include "shared/object_node.h"
#include "shared/game_state.h"
#include "shared/audio_commands.h"
#include "common.h"
#include "frontend/libcard/message.h"
#include "frontend/card.h"
#include "frontend/card/save_image.h"
#include "frontend/libcard.h"
#include "main/data.h"
#include "slus.h"



/* Saves the game to the selected slot: shows the failure notice, or refreshes the slot display, then returns to input
 * or, for a dungeon save, changes scene. */
void card_boot_save_selected_slot(CardSaveMenuBody *menu) {
    card_boot_prepare_save_buffer(CARD_SAVE_IMAGE, menu->selection, menu->mode);
    if (card_boot_write_save_via_temporary_path(menu->selection, CARD_SAVE_IMAGE) == 0) {
        menu->saved_callback = card_boot_update_save_slot_menu_input;
        card_boot_show_overwrite_failure_notice(NODE_HEADER(menu));
        NODE_HEADER(menu)->update_callback = card_boot_restore_saved_selection_callback;
    } else {
        card_boot_set_slot_details_selection(menu->slot_details, menu->selection, CARD_DETAILS_SAVE);
        card_boot_refresh_five_slot_objects(menu);
        card_boot_set_slot_selection_marker(menu->slots[menu->selection], 1);
        if (GAME_STATE->dungeon_save_marker != 0) {
            configure_shared_fade_primitive();
            NODE_HEADER(menu)->update_callback = release_card_records_and_request_scene_state_three;
        } else {
            SD_Call(AUDIO_MENU_CONFIRM);
            NODE_HEADER(menu)->update_callback = card_boot_update_save_slot_menu_input;
        }
    }
    card_boot_recheck_selected_channel();
    menu->progress_dialog_active = 0;
}
