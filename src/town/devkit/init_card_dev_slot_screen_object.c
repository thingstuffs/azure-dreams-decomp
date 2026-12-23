#include "common.h"
#include "frontend/card/slot_details.h"
#include "frontend/libcard/card_chooser.h"
#include "shared/object_node.h"
#include "frontend/card.h"
#include "town/devkit.h"
#include "frontend/card/server_imports.h"

#include "town/data.h"
extern const char card_memory_assert_format[];
extern const char card_memory_assert_filename[];

/* Creates or resets the town object, initializes its state, and installs its callback. */
void *init_card_dev_slot_screen_object(ObjectNodeHeader *request, s32 mode) {
    CardSlotScreenEffect *object;
    struct CardChooserBody *state;

    object = &card_slot_screen_effect_node;
    state = &object->body;
    if (find_active_list_node_80047FD8(object) != 0 || ((object = initialize_scene_object_in_buffer_8003C714(0, &card_slot_screen_effect_node, 0x19)) == 0 && (printf_8007C040(card_memory_assert_format, card_memory_assert_filename, 0x173), exit_8007BEF0(1), 1))) {
        release_devkit_node_handles(&object->node);
        card_slot_screen_effect_flags_store_alias[0] = card_slot_screen_effect_flags_load_alias[0] & 0x7FFF;
        bzero_8007BFE0(state, 0x44);
    }
    set_record_values(state, request, mode);
    object->node.update_callback = card_dev_create_slot_screen_objects;
    return object;
}
