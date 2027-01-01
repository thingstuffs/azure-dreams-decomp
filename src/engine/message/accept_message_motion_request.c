#include "engine/message/data.h"
#include "common.h"
#include "shared/object_index_slots.h"
#include "town/player/record.h"
#include "shared/town_object.h"
#include "shared/town_person_ids.h"

#include "engine/message.h"
#include "shared/object_node.h"

/* Stores a motion and its target for an idle slot's object. Returns 0 if the slot is active, else 1, even when
 * nothing is stored. */
s32 accept_message_motion_request(s32 motion_param, s32 target_x, s32 target_y, s32 packed_index) {
    ObjectIndexSlot *entries = object_index_slots;
    u8 entry_index = packed_index;
    ObjectIndexSlot *entry = entries + entry_index;
    void *body;
    ObjectNodeHeader *header;
    void (*type)();

    if (entry->active == 0) {
        if (entry_index != 0) {
            body = ms_mot_accpt_ow(entry_index);
            if (body != NULL) {
                header = NODE_HEADER(body);
                entry->motion_id = packed_index >> 8;
                entry->active = 1;
                entry->motion_param = motion_param;

                if (entry_index == TOWN_PERSON_PLAYER &&
                    (type = header->update_callback) != message_motion_type_a &&
                    type != message_motion_type_b) {
                    TownPlayerRecord *player = body;
                    player->target_x_or_item_subtype = target_x;
                    player->target_y_or_item_kind = target_y;
                } else {
                    TownObjectRecord *person = body;
                    person->target_x = target_x;
                    person->target_y = target_y;
                }
            }
        }
        return 1;
    }
    return 0;
}
