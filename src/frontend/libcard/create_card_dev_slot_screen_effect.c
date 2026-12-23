#include "common.h"
#include "frontend/card/slot_details.h"
#include "shared/object_node.h"
#include "main/data.h"
#include "frontend/card/server_imports.h"
#include "frontend/card.h"
#include "frontend/libcard/card_chooser.h"

extern const char card_memory_assert_format[];
extern const char card_memory_assert_filename[];
/* Reuse or allocate a devkit effect, initialize its payload, and attach its callback. */
CardSlotScreenEffect *create_card_dev_slot_screen_effect(ObjectNodeHeader *request, s32 mode) {
    CardSlotScreenEffect *effect = &card_slot_screen_effect_node;
    CardChooserBody *work = &effect->body;
    if (find_active_list_node_80047FD8(effect) ||
        ((effect = initialize_scene_object_in_buffer_8003C714(0, effect, 0x19)) == 0 &&
         (printf_8007C040(card_memory_assert_format, card_memory_assert_filename, 0x173), exit_8007BEF0(1), 1))) {
        release_devkit_node_handles(&effect->node);
        card_slot_screen_effect_flags &= 0x7FFF;
        bzero_8007BFE0(work, 0x44);
    }
    set_record_values(work, request, mode);
    effect->node.update_callback = card_dev_create_slot_screen_objects;
    return effect;
}
