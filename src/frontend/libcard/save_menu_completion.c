/* Leaving the card menu for the title scene, and refreshing its five slot windows. */

#include "common.h"
#include "engine/resource.h"
#include "frontend/card.h"
#include "frontend/libcard.h"

/* Removes the save menu and its five slot windows, closes the card events and resumes the timer. Then requests the
 * title scene.
 */

void release_card_records_and_request_scene_state_three(CardSaveMenuBody *menu) {
    card_boot_remove_save_menu(NODE_HEADER(menu));
    card_boot_close_events_and_resume_timer();
    request_scene_dispatch_state(SCENE_TITLE);
}


/* Runs card_boot_refresh_slot_window on each of five stored object addresses. */
void card_boot_refresh_five_slot_objects(CardSaveMenuBody *menu) {
    s32 object_index;

    for (object_index = 0; object_index < CARD_SLOT_COUNT; object_index++) {
        ObjectNodeHeader *window = menu->slots[object_index];
        card_boot_refresh_slot_window(window);
    }
}
