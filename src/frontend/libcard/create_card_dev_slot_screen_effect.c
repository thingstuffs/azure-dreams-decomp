#include "common.h"
#include "frontend/card/slot_details.h"
#include "shared/object_node.h"
#include "main/data.h"
#include "frontend/card/server_imports.h"
#include "frontend/card.h"
#include "frontend/libcard/card_chooser.h"

/* Create or reset the card slot screen for the request and mode; its parts are built by its next update. */
CardSlotScreenEffect *create_card_dev_chooser(ObjectNodeHeader *request, s32 mode) {
    CardSlotScreenEffect *effect = &card_slot_screen_effect_node;
    CardChooserBody *chooser = &effect->body;
    if (find_active_list_node_80047FD8(effect) ||
        ((effect = initialize_scene_object_in_buffer_8003C714(0, effect, 0x19)) == 0 &&
         (printf_8007C040(card_memory_assert_format, card_memory_assert_filename, 0x173), exit_8007BEF0(1), 1))) {
        release_devkit_node_handles(&effect->node);
        card_slot_screen_effect_flags &= ~NODE_REMOVE;
        bzero_8007BFE0(chooser, 0x44);
    }
    set_card_chooser_request_and_mode(chooser, request, mode);
    effect->node.update_callback = card_dev_create_slot_screen_objects;
    return effect;
}
