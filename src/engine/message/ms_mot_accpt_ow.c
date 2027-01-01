#include "common.h"
#include "engine/message/data.h"
#include "shared/object_index_slots.h"
#include "shared/object_node.h"
#include "shared/town_object.h"
#include "shared/town_person_ids.h"
#include "town/person/object.h"

#include "engine/message.h"

/* Returns object data for slot 1 or objects with matching type and data tags. */
void *ms_mot_accpt_ow(u8 object_index) {
    ObjectNodeHeader *node;
    void (*object_type)();
    void *body;

    node = object_index_slots[object_index].node;
    if (node == NULL) {
        return NULL;
    }

    body = NODE_BODY(node);
    if (object_index == TOWN_PERSON_PLAYER) {
        return body;
    }

    object_type = node->update_callback;
    if (object_type == message_motion_type_a || object_type == message_motion_type_b) {
        TownObjectRecord *person = body;
        if (person->state_callback == person_motion_tag) {
            return person;
        }
    }

    return NULL;
}
