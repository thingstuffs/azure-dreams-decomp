#include "engine/message/data.h"
#include "engine/message.h"
#include "common.h"
#include "shared/object_node.h"
#include "shared/town_object.h"
#include "town/player/record.h"
#include "shared/object_index_slots.h"
#include "town/person/cardinal_direction.h"
#include "town/person/person_object_lifecycle_g00659.h"

extern s32 map_angle_to_cardinal_direction(s32, void *); /* This call also passes the selected body in a1. */

/* anyone_now_ang_get: store the selected object's current angle in the script result. */
void anyone_now_ang_get(s32 object_slot) {
    ScriptController *controller = &runtime_script_state;
    ObjectNodeHeader *entry;
    u16 angle;

    if (object_slot != 0) {
        entry = object_index_slots[object_slot].object;
        if (entry != 0) {
            void *data = NODE_BODY(entry);
            if (object_slot == 1 && entry->update_callback != update_object_position_or_cleanup &&
                entry->update_callback != update_object_motion_and_flags) {
                TownPlayerRecord *player = data;
                angle = player->facing;
            } else {
                TownObjectRecord *actor = data;
                angle = actor->heading;
            }
            controller->variables[0] = map_angle_to_cardinal_direction((s16)angle, data);
        }
    }
}
