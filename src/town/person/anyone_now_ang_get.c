#include "engine/message/data.h"
#include "engine/message.h"
#include "common.h"
#include "shared/object_node.h"
#include "shared/town_object.h"
#include "town/player/record.h"
#include "shared/object_index_slots.h"
#include "town/person/cardinal_direction.h"
#include "town/person/person_object_lifecycle_g00659.h"
#include "town/person.h"
#include "shared/town_person_ids.h"


/* anyone_now_ang_get: if the object in the slot exists, store its heading as one of four directions in script
 * variable 0. */
void anyone_now_ang_get(s32 object_slot) {
    ScriptController *controller = &runtime_script_state;
    ObjectNodeHeader *entry;
    u16 angle;

    if (object_slot != 0) {
        entry = object_index_slots[object_slot].node;
        if (entry != 0) {
            void *body = NODE_BODY(entry);
            if (object_slot == TOWN_PERSON_PLAYER && entry->update_callback != update_object_position_or_cleanup &&
                entry->update_callback != update_person_state_and_facing_sprite) {
                TownPlayerRecord *player = body;
                angle = player->facing;
            } else {
                TownObjectRecord *actor = body;
                angle = actor->heading;
            }
            controller->script_data.variables[0] = map_angle_to_cardinal_direction(angle);
        }
    }
}
