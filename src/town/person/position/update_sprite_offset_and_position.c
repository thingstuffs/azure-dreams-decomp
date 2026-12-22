#include "common.h"
#include "shared/object_index_slots.h"
#include "shared/town_object.h"
#include "town/person/position.h"
#include "town/map/variant_data.h"


extern void install_object_handler_and_clear_slot_flag(); /* K&R: retail passes three arguments to this one-parameter function */


/* Update the sprite position using frame offsets, save the object position, and apply the update. */
void update_sprite_offset_and_position(TownObjectRecord *object, ObjectPosition *position, struct SpriteFrameState *sprite_arg)
{
    TownSpawnEntry *spawn_entry;
    TownSpawnEntry *written_entry;
    u32 flags;
    s32 x_offset;
    s32 y_offset;

    object_index_slots[object->slot].motion_id = 0;
    spawn_entry = object->spawn_entry;
    if (spawn_entry != NULL && ((flags = spawn_entry->creation_argument) & 0xC0000000) == 0xC0000000) {
        u32 table_select = (flags >> 23) & 1;
        u32 frame_index = (flags >> 24) & 0x3F;

        TownRectangle *rectangle;

        if (table_select == 0) {
            rectangle = &town_building_records[frame_index].position_entry;
        } else {
            rectangle = &town_map_variants[frame_index].position_entry;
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
    install_object_handler_and_clear_slot_flag(object, position, sprite_arg);
}
