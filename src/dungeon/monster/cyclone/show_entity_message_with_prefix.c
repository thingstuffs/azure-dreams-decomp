#include "common.h"
#include "shared/entity.h"
#include "dungeon/item.h"
#include "dungeon/item/message.h"
#include "dungeon/monster/cyclone.h"
#include "dungeon/system.h"

extern u8 D_800E1F7B[];
extern u8 D_800E1F93[];
#include "shared/dungeon_floor.h"
#include "shared/object_node.h"

/* Processes the input, then dispatches or finalizes the result according to the mode. */
void show_entity_message_with_prefix(s32 dispatch_mode, ActorRecord *input) {
    void *result;

    result = get_unused_text_buffer();
    if (dispatch_mode << 16) {
        clear_byte_and_advance(expand_text_control_codes(D_800E1F7B, append_entity_display_text(input, result)));
    } else {
        clear_byte_and_advance(expand_text_control_codes(dungeon_cyclone_exclamation_message,
            append_entity_display_text(input, expand_text_control_codes(D_800E1F93, result))));
    }
    display_text_with_fullwidth_adjustment(result);
}
