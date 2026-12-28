#include "common.h"
#include "shared/object_index_slots.h"
#include "town/person.h"
#include "town/data.h"
#include "slus/data.h"

#include "town/person/state.h"

/* Deactivate the town slot, apply its variant to the object and its spawn entry, and update the object. */
void set_origin_heading_and_clear_slot_motion(TownObjectRecord *town_object, ObjectPosition *position, SpriteFrameState *sprite)
{
    u32 slot;
    u8 raw_variant;
    ObjectIndexSlot *slot_table;
    ObjectIndexSlot *entry;
    TownSpawnEntry *spawn_entry;

    slot_table = object_index_slots;
    entry = &slot_table[town_object->slot];
    raw_variant = entry->motion_param;
    entry->motion_id = 0;
    spawn_entry = town_object->spawn_entry;
    slot = raw_variant & 3;
    if (spawn_entry != 0) {
        spawn_entry->facing_index = slot;
    }
    town_object->origin_heading = town_facing_angles[slot];
    install_object_handler_and_clear_slot_flag(town_object, position, sprite);
}
