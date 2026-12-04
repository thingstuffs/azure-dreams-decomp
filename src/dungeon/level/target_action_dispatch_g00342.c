#include "engine/graphics/sprite_animation.h"
#include "shared/item_ids.h"
#include "dungeon/level/tile_flags.h"
#include "shared/actor_status_ids.h"
#include "dungeon/level/target_action_dispatch_g00342.h"
#include "dungeon/level.h"
#include "dungeon/item.h"

/* Selects and initializes an entry at the given position, returning its slot. */
s32 place_floor_trap_at_tile(s16 x, s16 y, s16 z, s32 type_id, ObjectNodeHeader *attached_node) {
    s16 slot;
    s32 free_slot;
    s32 entry_type;
    DungeonItemEntry *entries;
    DungeonItemEntry *entry;

    entry_type = type_id;
    slot = find_entry_at_tile_coordinates(x, y, z);
    if (slot < 0) {
        free_slot = find_first_free_map_entry();
        if ((s16)free_slot < 0) {
            free_slot = 0x1F;
        }
        slot = free_slot;
    }
    clear_slot_and_detach_entity(slot);
    entries = floor_objects;
    entry = &entries[slot];
    entry->kind = ITEM_KIND_TRAP;
    entry->flags = 0xC0;
    entry->subtype = entry_type;
    entry->amount = 0;
    dungeon_floor_object_positions[slot].x = (s8) x;
    dungeon_floor_object_positions[slot].y = (s8) y;
    cycle_map_cell_flags(x, y, TILE_HAS_OBJECT);
    dungeon_floor_object_positions[slot].height = z;
    dungeon_floor_object_positions[slot].flags = 0;
    dungeon_floor_object_positions[slot].attached_node = attached_node;
    dungeon_floor_object_positions[slot].sprite_source_word = *(s32 *)(((s32) (entry_type << 0x10) >> 0xE) + (u8 *)floor_object_sprite_sources);
    return slot;
}

/* Process the target with parameters 7 and 0x10 and report success. */
s32 apply_speed_status_to_target(void *target) {
    set_or_clear_actor_status_slot(target, STATUS_SPEED, 0x10);
    return 1;
}

/* Handle a nonzero type 2 query result and always return success. */
s32 clear_confusion_status(ActorRecord *object) {
    if ((get_entity_effect_value(object, STATUS_CONFUSION) << 16) != 0) {
        clear_slots_of_type(object, STATUS_CONFUSION);
        adjust_source_value_and_finalize(object, confusion_cleared_text);
        return 1;
    }
    return 1;
}

/* Calls the selected handler and updates object and slot status on success. */
s32 call_slot_handler_and_update_status(s32 handler_id, ActorRecord *object, s32 slot_id, s8 update_state) {
    s32 result;
    DungeonFloorObjectPosition *status;
    u8 *slot_base;
    s16 slot_index = slot_id;

    trap_request_blocked = update_state;
    result = floor_trap_effect_handlers[(s16) handler_id](object, slot_index, slot_id << 0x10);
    if (result != 0) {
        if (trap_request_blocked != 0) {
            process_unflagged_linked_entries_alt(object->next_actor_header);
            process_unflagged_linked_entries(object->next_actor_header);
            g_dungeon_status.flags |= 0x812;
        }
        slot_base = (u8 *) dungeon_floor_object_positions;
        status = (DungeonFloorObjectPosition *) (slot_base + slot_index * 0x18);
        if (status->flags & 0x40) {
            select_record_entry_and_value(status, floor_object_sprite_sources[floor_objects[slot_index].subtype], 0);
            status->flags &= 0xF7FF;
        }
    }
    return result;
}
