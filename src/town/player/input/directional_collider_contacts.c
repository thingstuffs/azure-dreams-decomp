/* direction entry status. */
#include "town/player/input/directional_collider_contacts.h"
#include "town/player.h"
#include "town/system.h"

/*
 * Converts held buttons to a camera-relative eight-way direction and searches four available slots
 * for a matching direction. Saves the entry and slot, returning -1 for entry type one, one for
 * another match, or zero when absent.
 */
s32 select_entry_by_input_direction(MovingCollider *collider) {
    s16 angle;
    s32 direction;
    s32 slot;
    u8 entry_type;
    s32 special_type;
    s32 direction_index;
    SceneCollider *entry;

    angle = input_angle_with_offset(g_game_work.controller.held, g_game_work.view.camera_rotation.parts.viewAngle);
    if (angle != -1) {
        direction_index = 0;
        direction = ((angle + ANGLE_STEP / 2) / ANGLE_STEP) & DIRECTION_MASK;
        special_type = COLLIDER_SCRIPT;
        do {
            if (direction == entry_direction_octants[direction_index]) {
                slot = entry_slot_indices[direction_index];
                if (collider->contact_counts[slot] != 0) {
                    entry = collider->slots[slot];
                    collider->selected_face = slot;
                    collider->head.selected = entry;
                    entry_type = entry->mode;
                    if (entry_type == special_type) {
                        return DIRECTION_ENTRY_SCRIPT;
                    }
                    return DIRECTION_ENTRY_MOVE;
                }
            }
            direction_index++;
        } while (direction_index < 4);
    }
    return DIRECTION_ENTRY_NONE;
}

/* Check the camera-relative pad direction. Return -1 for a mode 1 contact, 1 for another contact and 0 for none. */
s32 get_status_active_entry_matching_direction(MovingCollider *entries) {
    s16 angle;
    s32 direction;
    s32 slot;
    s32 blocked_state;
    s32 entry_index;
    SceneCollider *entry;

    angle = input_angle_with_offset(g_game_work.controller.held, g_game_work.view.camera_rotation.parts.viewAngle);
    if (angle != -1) {
        entry_index = 0;
        direction = ((angle + ANGLE_STEP / 2) / ANGLE_STEP) & DIRECTION_MASK;
        blocked_state = COLLIDER_SCRIPT;
        do {
            if (direction == entry_direction_octants[entry_index]) {
                slot = entry_slot_indices[entry_index];
                if (entries->contact_counts[slot] != 0) {
                    entry = entries->slots[slot];
                    if (entry->mode == blocked_state) {
                        return DIRECTION_ENTRY_SCRIPT;
                    }
                    return DIRECTION_ENTRY_MOVE;
                }
            }
            entry_index++;
        } while (entry_index < 4);
    }
    return DIRECTION_ENTRY_NONE;
}
