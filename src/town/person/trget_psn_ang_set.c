#include "common.h"
#include "shared/object_node.h"
#include "town/person.h"
#include "town/player/record.h"
#include "shared/sprite_frame_state.h"
#include "shared/town_object.h"
#include "shared/object_index_slots.h"
#include "town/data.h"
#include "slus/data.h"
#include "town/person/person_object_lifecycle_g00659.h"


/* trget_psn_ang_set: turn the object in a slot to a table direction; a person also reloads its normal animations, the
 * player only turns. */
void trget_psn_ang_set(s32 object_slot, s32 angle_index)
{
    ObjectIndexSlot *table;
    s32 object_index;
    void *object_kind;
    u16 angle;
    void *object;
    ObjectNodeHeader *entry;
    PersonDescriptor *child;
    TownObjectRecord *object_data;

    table = object_index_slots;
    object_index = (s8)object_slot;
    object = table[object_index].node;
    if (object != 0) {
        angle = town_facing_angles[(s8)angle_index];
        entry = object;
        object_data = NODE_BODY(object);
        if (object_index == object_data->slot) {
            if (object_index == 1) {
                object_kind = entry->update_callback;
                if (object_kind != update_object_position_or_cleanup && object_kind != update_person_state_and_facing_sprite) {
                    TownPlayerRecord *player = NODE_BODY(object);

                    player->facing = angle;
                    return;
                }
            }
            child = object_data->descriptor;
            object_data->origin_heading = angle;
            object_data->heading = angle;
            set_direction_animations(object_data, entry->sprite,
                          child->entries[1]);
        }
    }
}
