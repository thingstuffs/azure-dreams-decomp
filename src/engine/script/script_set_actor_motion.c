#include "engine/message/data.h"
#include "engine/message.h"
#include "shared/object_index_slots.h"
#include "town/player/record.h"
#include "shared/town_object.h"
#include "shared/object_node.h"

#include "engine/script.h"
#include "slus/data.h"

#include "town/event/carried_item_responses.h"

/* Opcode 0x0F: Set actor motion/expression (u8 actor, u8 motion; no motion byte for actor 0); waits while the actor is busy. */
void script_set_actor_motion(MessageWindow *window) {
    u8 *cursor = window->cursor;
    u8 *motion_cursor;
    u8 index_byte = *cursor;
    s32 entry_index;
    ObjectIndexSlot *entries;
    ObjectIndexSlot *entry;
    ScriptController *controller;
    void *object;
    ObjectNodeHeader *object_header;
    void (*object_type)();

    cursor++;
    window->cursor = cursor;
    entry_index = index_byte & 0xFF;
    entries = object_index_slots;
    entry = entries + entry_index;
    controller = window->controller;
    if (entry->active == 0) {
        if (entry_index == 0) {
            return;
        }

        do {
            object = ms_mot_accpt_ow(entry_index);
        } while (0);
        if (object != NULL) {
            TownObjectRecord *person;

            object_header = NODE_HEADER(object);
            motion_cursor = window->cursor;
            entry->motion_id = *motion_cursor;
            motion_cursor++;
            window->cursor = motion_cursor;
            entry->active = 1;
            entry->motion_param = controller->script_data.variables[0];

            if (entry_index == 1 &&
                (object_type = object_header->update_callback) != message_motion_type_a &&
                object_type != message_motion_type_b) {
                TownPlayerRecord *player = object;
                player->target_x_or_item_subtype = controller->script_data.variables[1];
                player->target_y_or_item_kind = controller->script_data.variables[2];
                return;
            }

            person = object;
            person->target_x = controller->script_data.variables[1];
            person->target_y = controller->script_data.variables[2];
        } else {
            window->message_handler = wait_message_motion_accept;
            window->entry_index = index_byte;
            window->motion_timer = 16;
            window->cursor -= 2;
        }
    } else {
        do {
            window->cursor = cursor - 2;
            window->entry_index = index_byte;
            window->message_handler = wait_message_entry_ready;
        } while (0);
    }
}
