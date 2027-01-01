#include "common.h"
#include "shared/object_index_slots.h"
#include "shared/town_object.h"
#include "town/person/position.h"
#include "town/map/variant_data.h"

#include "town/person/state.h"
#include "town/scene/object.h"

/* Make the target the person's new origin and save it in the spawn entry, relative to the tagged building or map
 * variant, then resume normal dispatch. */
void save_person_target_as_spawn_position(TownObjectRecord *object, ObjectPosition *position,
                                          struct SpriteFrameState *sprite) {
    TownSpawnEntry *spawn_entry;
    TownSpawnEntry *written_entry;
    u32 creation_argument;
    s32 x_offset;
    s32 y_offset;

    object_index_slots[object->slot].motion_id = 0;
    spawn_entry = object->spawn_entry;
    if (spawn_entry != NULL &&
        SPAWN_WORD_IS_KEY(creation_argument = spawn_entry->creation_argument.resource_key_or_address)) {
        u32 table_select = (creation_argument >> OBJECT_SET_BANK_SHIFT) & 1;
        u32 record_index = (creation_argument >> OBJECT_SET_GROUP_SHIFT) & OBJECT_SET_GROUP_MASK;

        TownRectangle *rectangle;

        if (table_select == 0) {
            rectangle = &town_building_records[record_index].position_entry;
        } else {
            rectangle = &town_map_variants[record_index].position_entry;
        }
        x_offset = rectangle->origin_x + (u16)rectangle->x_offset;
        y_offset = rectangle->origin_y + (u16)rectangle->y_offset;
    } else {
        y_offset = x_offset = 0;
    }
    if (spawn_entry != NULL) {
        /* The routine reads the spawn entry again for each coordinate store. */
        written_entry = object->spawn_entry;
        written_entry->x_offset = object->target_x - x_offset;
        written_entry = object->spawn_entry;
        written_entry->y_offset = object->target_y - y_offset;
    }
    object->origin_x = object->target_x;
    object->origin_y = object->target_y;
    install_object_handler_and_clear_slot_flag(object, position, sprite);
}
