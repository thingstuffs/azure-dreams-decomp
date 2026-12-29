#include "common.h"
#include "frontend/card/slot_details.h"
#include "frontend/libcard/card_chooser.h"
#include "shared/object_node.h"
#include "frontend/card.h"
#include "town/devkit.h"
#include "frontend/card/server_imports.h"

#include "town/data.h"

/* Creates the card chooser node, or resets it if active, stores the request and mode, and sets
 * card_dev_create_slot_screen_objects to run next. */
void *init_card_dev_slot_screen_object(ObjectNodeHeader *request, s32 mode) {
    CardSlotScreenEffect *object;
    struct CardChooserBody *chooser;

    object = &card_slot_screen_effect_node;
    chooser = &object->body;
    if (find_active_list_node_80047FD8(object) != 0 || ((object = initialize_scene_object_in_buffer_8003C714(0, &card_slot_screen_effect_node, 0x19)) == 0 && (printf_8007C040(card_memory_assert_format, card_memory_assert_filename, 0x173), exit_8007BEF0(1), 1))) {
        release_devkit_node_handles(&object->node);
        card_slot_screen_effect_flags_store_alias[0] = card_slot_screen_effect_flags_load_alias[0] & 0x7FFF;
        bzero_8007BFE0(chooser, 0x44);
    }
    set_card_chooser_request_and_mode(chooser, request, mode);
    object->node.update_callback = card_dev_create_slot_screen_objects;
    return object;
}
