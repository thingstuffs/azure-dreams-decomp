#include "common.h"
#include "shared/object_index_slots.h"
#include "town/person.h"
#include "town/data.h"
#include "slus/data.h"

#include "town/person/state.h"

/* Use the low two bits of the motion parameter for the home heading and any spawn entry's facing. Clear the motion
 * command and restore the normal handler. */
void set_origin_heading_and_clear_slot_motion(TownObjectRecord *town_object, ObjectPosition *position,
                                              SpriteFrameState *sprite) {
    u32 facing_index;
    u8 motion_param;
    ObjectIndexSlot *slot_table;
    ObjectIndexSlot *entry;
    TownSpawnEntry *spawn_entry;

    slot_table = object_index_slots;
    entry = &slot_table[town_object->slot];
    motion_param = entry->motion_param;
    entry->motion_id = 0;
    spawn_entry = town_object->spawn_entry;
    facing_index = motion_param & 3;
    if (spawn_entry != NULL) {
        spawn_entry->facing_index = facing_index;
    }
    town_object->origin_heading = town_facing_angles[facing_index];
    install_object_handler_and_clear_slot_flag(town_object, position, sprite);
}
