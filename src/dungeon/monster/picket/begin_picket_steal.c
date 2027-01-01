#include "shared/entity.h"
#include "common.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "dungeon/system/random.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dungeon_trail_views.h"
#include "shared/dungeon_item_entries.h"
#include "dungeon/item.h"
#include "dungeon/item/message.h"
#include "dungeon/system.h"

#include "dungeon/player/object/action_state.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/data.h"
#include "dungeon/monster/picket.h"
#include "shared/actor_status_flags.h"
#include "shared/item_ids.h"

/* Picket steals once no activity is pending: the item is taken here, before the dash, and the message tells how it
 * went. A confused Picket first turns at random. */
void begin_picket_steal(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                        ActorRecord *actor) {
    void *message_start;
    u8 *text_cursor;
    s32 property_flags;
    DungeonItemEntry *item;

    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && (has_pending_dungeon_activity(actor) == 0)) {
        if (actor->creature.state_flags & ACTOR_CONFUSED) {
            property_flags = actor->creature.property_flags;
            if (!(property_flags & ACTOR_CONFUSION_ROLLED)) {
                property_flags |= ACTOR_CONFUSION_ROLLED;
                actor->creature.property_flags = property_flags;
                actor->creature.facing += (generate_random_value() & DIRECTION_MASK) << DIRECTION_SHIFT;
            }
        }
        message_start = get_unused_text_buffer();
        if (actor->creature.carried_item.kind == ITEM_KIND_NONE) {
            item = take_item_from_tile_ahead_or_neighbor(sprite, actor);
            if (item != NULL) {
                actor->creature.carried_item = *item;
                text_cursor = append_item_name_with_value(
                    item, expand_text_control_codes(
                              &dungeon_picket_steal_item_lead_message,
                              write_text_byte_and_advance(
                                  SCRIPT_OP_NEW_LINE,
                                  expand_text_control_codes(&picket_steal_actor_suffix_text,
                                                            append_entity_display_text(actor, message_start)))));
                text_cursor = expand_text_control_codes(&dungeon_picket_exclamation_message, text_cursor);
            } else {
                text_cursor = expand_text_control_codes(&dungeon_picket_steal_failed_tail_message,
                                                        append_entity_display_text(actor, message_start));
            }
        } else {
            text_cursor = expand_text_control_codes(&dungeon_picket_steal_failed_tail_message,
                                                    append_entity_display_text(actor, message_start));
        }
        clear_byte_and_advance(text_cursor);
        display_text_with_fullwidth_adjustment(message_start);
        body->action_id = PICKET_STATE_STEAL;
        body->action_callback.handler = NULL;
        body->action_phase = 0;
        SELECT_VIEW_FRAMES(sprite, picket_steal_direction_frames, actor->creature.facing);
        actor->creature.pending_turn_updates--;
        g_dungeon_status.activity_counts.parts.pending_action_count++;
    }
}
