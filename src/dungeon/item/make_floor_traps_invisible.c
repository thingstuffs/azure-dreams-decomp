#include "dungeon/actor/status.h"
#include "shared/entity_action_selectors.h"
#include "shared/dungeon_item_entries.h"
#include "common.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"
#include "dungeon/item.h"
#include "dungeon/player/item.h"
#include "dungeon/item/message.h"
#include "dungeon/system.h"


#include "dungeon/player/state.h"
#include "dungeon/actor.h"

#include "shared/dungeon_floor.h"


struct DroppedObjectMotionBody;
/* Uses the trap hiding item: hides the floor's traps if the player is in a room. A monster eats it instead, and
 * thrown it attacks. */
s32 make_floor_traps_invisible(ActorRecord *entity, DungeonItemEntry *event, s16 event_type,
    struct DroppedObjectMotionBody *event_arg) {
    void *message_arg;
    DungeonItemEntry *slot;
    DungeonGlobalStatus *event_state;
    u16 *pending_count;
    void *message_buf;
    void *message_end;
    s32 slot_index;

    if (event_type == 0xD) {
        return resolve_item_attack(event, event_arg);
    }
    if (entity == dungeon_player_actor) {
        ((PlayerRecord *)entity)->pending_item_action = event;
        begin_mode_selected_item_action(entity, &view_reference_entity, &reference_tile_object, entity);
        return 0;
    }
    if ((u32)entity < KSEG1_BASE) {
        display_actor_item_status_message(entity, event);
        if (feed_actor_restore_mp(
                entity,
                species_feed_gains[entity->creature.species] & FEED_GAIN_MASK,
                event) == 0) {
            place_actor_item(entity, event);
            return 1;
        }
    } else {
        create_view_color_flash(0xC02020, 1);
        message_buf = get_unused_text_buffer();

        message_arg = message_buf;
        if (reference_tile_object.room_index >= 0) {
            for (slot_index = 0; slot_index < FLOOR_OBJECT_COUNT; slot_index++) {
                slot = &floor_objects[slot_index];
                if (slot->kind != 0 && slot->subtype != 0) {
                    if (!(slot->flags & TRAP_STAYS_HIDDEN)) {
                        slot->flags |= TRAP_HIDDEN;
                    }
                }
            }

            clear_byte_and_advance(message_arg);
        } else {
            message_end = expand_text_control_codes(trap_hiding_fallback_message, message_buf);
            clear_byte_and_advance(message_end);
        }
        display_text_with_fullwidth_adjustment(message_buf);
    }
    event_state = &g_dungeon_status;
    pending_count = &event_state->activity_counts.parts.pending_action_count;
    *pending_count = *pending_count - 1;
    clear_item_slot(event);
    return 1;
}
