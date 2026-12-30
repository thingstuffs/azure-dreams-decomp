#include "dungeon/level/room_flags.h"
#include "shared/dungeon_item_entries.h"
#include "shared/entity_action_selectors.h"
#include "common.h"
#include "shared/dungeon_floor.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"
#include "dungeon/item.h"

#include "shared/object_node.h"

#include "dungeon/player/item.h"
#include "dungeon/actor.h"
#include "shared/object_node.h"
#include "dungeon/item/message.h"
#include "dungeon/item/state.h"
#include "dungeon/system.h"

struct DroppedObjectMotionBody;
#include "dungeon/player/state.h"
#include "dungeon/player/state/clear_slot_and_update_linked_state_api.h"
#include "dungeon/player.h"

/* Uses a holy item: puts a timed Holy Beam on the user's room if it has none. A monster eats it instead, and thrown
 * it attacks. */
s32 use_item_to_make_room_holy(ActorRecord *target, DungeonItemEntry *item, s16 action_type,
                               struct DroppedObjectMotionBody *thrown) {
    SpriteFrameState *sprite;
    u8 *text_cursor;
    void *message_start;
    s8 room_index;

    if (action_type == ITEM_ACTION_THROW_HIT) {
        return resolve_item_attack(item, thrown);
    }

    if (target == &dungeon_player_actor->actor) {
        dungeon_player_actor->pending_item_action = item;
        begin_mode_selected_item_action(target, &view_reference_entity, &reference_tile_object, target);
        return 0;
    }

    if (!ITEM_TARGET_IS_RESUMED(target)) {
        display_actor_item_status_message(target, item);
        if (feed_actor_restore_mp(target,
                                  species_feed_gains[target->creature.species] & FEED_GAIN_MASK,
                                  item) == 0) {
            place_actor_item(target, item);
            return 1;
        }
    } else {
        sprite = NODE_HEADER(target)->sprite;
        room_index = sprite->room_index;
        if (room_index >= 0 && !(dungeon_rooms[room_index].flags & ROOM_HOLY_BEAM)) {
            if (create_timed_region_flag_expiry(sprite->tile_x,
                                                sprite->tile_y,
                                                target->creature.ground_height,
                                                item->subtype, room_index) == NULL) {
                return 0;
            }

            dungeon_rooms[sprite->room_index].flags |= ROOM_HOLY_BEAM;
            create_view_color_flash(0x20C0C0, 1);
            text_cursor = get_unused_text_buffer();
            message_start = text_cursor;
            text_cursor = expand_text_control_codes(room_holy_beam_message, text_cursor);
            clear_byte_and_advance(text_cursor);
            display_text_with_fullwidth_adjustment(message_start);
        } else {
            display_formatted_context_message(room_holy_beam_fallback_message);
        }
    }

    g_dungeon_status.activity_counts.parts.pending_action_count--;
    clear_item_slot(item);
    return 1;
}
