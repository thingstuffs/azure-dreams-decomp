#include "shared/item_ids.h"
#include "dungeon/item.h"
#include "shared/tile_object.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/dungeon_item_entries.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"
#include "dungeon/level.h"
#include "dungeon/level/floor_object_positions.h"
#include "dungeon/level/map_cell_flags.h"
#include "dungeon/actor/state.h"
#include "dungeon/item/position.h"
#include "dungeon/effect/dispatch.h"
#include "dungeon/item/state.h"
#include "dungeon/player/state.h"
#include "dungeon/system.h"
#include "dungeon/player/item.h"
#include "dungeon/item/message.h"
#include "dungeon/level/tile.h"
#include "shared/audio_commands.h"
#include "dungeon/player.h"

/* Uses the item: the player's use is deferred; another actor gets a chaos trap on its tile, a confusion attempt, and
 * the item is used up. */
s32 apply_malicious_light_tile_item(struct ActorRecord *actor, DungeonItemEntry *item, s16 action_type) {
    s16 entry_index;
    u8 *text_cursor;
    void *message_start;
    ObjectNodeHeader *object_addr;
    DungeonGlobalStatus *counter_base;
    SpriteFrameState *sprite;
    CentralChildEffectState *placed_effect;
    DungeonFloorObjectPosition *entries;

    if (actor == &dungeon_player_actor->actor) {
        dungeon_player_actor->pending_item_action = item;
        begin_mode_selected_item_action(actor, &view_reference_entity, &reference_tile_object, actor);
        return 0;
    }

    sprite = NODE_HEADER(actor)->sprite;
    object_addr = create_central_and_child_effects(sprite->tile_x, sprite->tile_y,
                                                   actor->creature.ground_height,
                                                   TILE_PULSE_SUBTRACT_RGB, item->subtype);
    if (object_addr != NULL) {
        play_sound_if_enabled(AUDIO_MALICIOUS_LIGHT);
        placed_effect = NODE_BODY(object_addr);
        entry_index = place_floor_trap_at_tile(sprite->tile_x, sprite->tile_y,
                                               actor->creature.ground_height, TRAP_ID_CHAOS, object_addr);
        entries = dungeon_floor_object_positions;
        placed_effect->slot_index = entry_index;
        entries[entry_index].sprite_source = NULL;
        text_cursor = get_unused_text_buffer();
        message_start = text_cursor;

        if (action_type == ITEM_ACTION_THROW_HIT) {
            text_cursor = append_item_name_with_value(item, text_cursor);
            text_cursor = expand_text_control_codes(malicious_light_after_item_name_text, text_cursor);
            text_cursor = append_entity_display_text(actor, text_cursor);
            text_cursor = expand_text_control_codes(malicious_light_period, text_cursor);
            text_cursor = append_sixteen_frame_wait(text_cursor);
            clear_byte_and_advance(text_cursor);
            display_text_with_fullwidth_adjustment(message_start);
        }

        display_formatted_context_message(malicious_light_follow_up_message);
        try_apply_confusion_status(actor, CONFUSION_LIGHT_THRESHOLD, 16);
        set_tile_flags_or_count_occupant(sprite->tile_x, sprite->tile_y, TILE_MALICIOUS_LIGHT);
        clear_item_slot(item);
        counter_base = &g_dungeon_status;
        counter_base->activity_counts.parts.pending_action_count--;
        return 1;
    }
    return 0;
}
