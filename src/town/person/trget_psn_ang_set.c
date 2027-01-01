#include "common.h"
#include "shared/object_node.h"
#include "town/person.h"
#include "town/player/record.h"
#include "shared/sprite_frame_state.h"
#include "shared/town_object.h"
#include "shared/town_person_ids.h"
#include "shared/object_index_slots.h"
#include "town/data.h"
#include "slus/data.h"
#include "town/person/person_object_lifecycle.h"

/* trget_psn_ang_set: turn the object in a slot to a table direction; a person also reloads its normal animations, the
 * player only turns. */
void trget_psn_ang_set(s32 object_slot, s32 angle_index) {
    ObjectIndexSlot *table;
    s32 object_index;
    void (*update_callback)();
    u16 angle;
    ObjectNodeHeader *object;
    ObjectNodeHeader *entry;
    PersonDescriptor *descriptor;
    TownObjectRecord *object_data;

    table = object_index_slots;
    object_index = (s8)object_slot;
    object = table[object_index].node;
    if (object != NULL) {
        angle = town_facing_angles[(s8)angle_index];
        entry = object;
        object_data = NODE_BODY(object);
        if (object_index == object_data->slot) {
            if (object_index == TOWN_PERSON_PLAYER) {
                update_callback = entry->update_callback;
                if (update_callback != update_object_position_or_cleanup &&
                    update_callback != update_person_state_and_facing_sprite) {
                    TownPlayerRecord *player = NODE_BODY(object);

                    player->facing = angle;
                    return;
                }
            }
            descriptor = object_data->descriptor;
            object_data->origin_heading = angle;
            object_data->heading = angle;
            set_direction_animations(object_data, entry->sprite,
                                     descriptor->entries[1]);
        }
    }
}
