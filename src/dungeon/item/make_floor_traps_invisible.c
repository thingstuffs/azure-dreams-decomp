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
#include "dungeon/player.h"
#include "shared/item_ids.h"

struct DroppedObjectMotionBody;
/* Uses the trap hiding item: hides the floor's traps if the player is in a room. A monster eats it instead, and
 * thrown it attacks. */
s32 make_floor_traps_invisible(ActorRecord *entity, DungeonItemEntry *item, s16 action_type,
                               struct DroppedObjectMotionBody *thrown) {
    u8 *empty_message;
    DungeonItemEntry *slot;
    DungeonGlobalStatus *dungeon_status;
    u16 *pending_count;
    void *message_buf;
    void *message_end;
    s32 slot_index;

    if (action_type == ITEM_ACTION_THROW_HIT) {
        return resolve_item_attack(item, thrown);
    }
    if (entity == &dungeon_player_actor->actor) {
        dungeon_player_actor->pending_item_action = item;
        begin_mode_selected_item_action(entity, &view_reference_entity, &reference_tile_object, entity);
        return 0;
    }
    if (!ITEM_TARGET_IS_RESUMED(entity)) {
        display_actor_item_status_message(entity, item);
        if (feed_actor_restore_mp(
                entity,
                species_feed_gains[entity->creature.species] & FEED_GAIN_MASK,
                item) == 0) {
            place_actor_item(entity, item);
            return 1;
        }
    } else {
        create_view_color_flash(0xC02020, 1);
        message_buf = get_unused_text_buffer();

        empty_message = message_buf;
        if (reference_tile_object.room_index >= 0) {
            for (slot_index = 0; slot_index < FLOOR_OBJECT_COUNT; slot_index++) {
                slot = &floor_objects[slot_index];
                if (slot->kind != ITEM_KIND_NONE && slot->subtype != 0) {
                    if (!(slot->flags & TRAP_STAYS_HIDDEN)) {
                        slot->flags |= TRAP_HIDDEN;
                    }
                }
            }

            clear_byte_and_advance(empty_message);
        } else {
            message_end = expand_text_control_codes(trap_hiding_fallback_message, message_buf);
            clear_byte_and_advance(message_end);
        }
        display_text_with_fullwidth_adjustment(message_buf);
    }
    dungeon_status = &g_dungeon_status;
    pending_count = &dungeon_status->activity_counts.parts.pending_action_count;
    (*pending_count)--;
    clear_item_slot(item);
    return 1;
}
