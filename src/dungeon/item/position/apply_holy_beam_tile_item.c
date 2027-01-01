#include "shared/item_ids.h"
#include "shared/actor_status_flags.h"
#include "shared/entity.h"
#include "shared/dungeon_item_entries.h"
#include "shared/actor_status_ids.h"
#include "common.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"
#include "shared/dungeon_moving_views.h"
#include "shared/object_links.h"
#include "dungeon/level.h"
#include "dungeon/level/floor_object_positions.h"
#include "dungeon/item/position.h"
#include "dungeon/item/state.h"
#include "dungeon/player/state.h"
#include "dungeon/system.h"
#include "engine/entity.h"

#include "dungeon/player/item.h"
#include "dungeon/item.h"
#include "dungeon/item/message.h"
#include "dungeon/effect/dispatch.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "dungeon/level/tile.h"
#include "shared/monster_ids.h"
#include "shared/audio_commands.h"
#include "dungeon/player.h"

/* Defer player use. Place Holy Light on the target's tile and clear confusion. A thrown hit can bring an eligible
 * monster onto the player's side. */
s32 apply_holy_beam_tile_item(ActorRecord *body, DungeonItemEntry *item, s16 action_type) {
    SpriteFrameState *sprite;
    CentralChildEffectState *placed_effect;
    DungeonFloorObjectPosition *entries;
    ObjectNodeHeader *node;
    u8 *text;
    void *message_start;
    s16 entry_index;

    if (body == &dungeon_player_actor->actor) {
        dungeon_player_actor->pending_item_action = item;
        begin_mode_selected_item_action(body, &view_reference_entity, &reference_tile_object, body);
        return 0;
    }

    sprite = NODE_HEADER(body)->sprite;
    node = create_central_and_child_effects(sprite->tile_x,
                                            sprite->tile_y,
                                            body->creature.ground_height, TILE_PULSE_RGB, item->subtype);
    if (node == NULL) {
        return 0;
    }

    play_sound_if_enabled(AUDIO_HOLY_BEAM);
    placed_effect = NODE_BODY(node);
    entry_index = place_floor_trap_at_tile(sprite->tile_x,
                                           sprite->tile_y,
                                           body->creature.ground_height, TRAP_ID_HOLY_LIGHT, node);
    entries = dungeon_floor_object_positions;
    placed_effect->slot_index = entry_index;
    entries[entry_index].sprite_source = NULL;

    message_start = get_unused_text_buffer();
    text = write_text_byte_and_advance(SCRIPT_OP_CLEAR_TEXT_WINDOW, message_start);

    if (action_type == ITEM_ACTION_THROW_HIT) {
        text = append_sixteen_frame_wait(expand_text_control_codes(
            holy_beam_period,
            append_entity_display_text(body, expand_text_control_codes(holy_beam_after_item_name_text,
                                                                       append_item_name_with_value(item, text)))));

        if (!(body->creature.state_flags & ACTOR_PLAYER_SIDE) &&
            body->creature.species < MONSTER_GHOSH) {
            update_map_cell_flags_with_item_limit(sprite->tile_x,
                                                  sprite->tile_y, TILE_OTHER_SIDE_COUNT_MASK);
            body->creature.state_flags |= ACTOR_PLAYER_SIDE;
            set_tile_flags_or_count_occupant(sprite->tile_x,
                                             sprite->tile_y, TILE_PLAYER_SIDE_COUNT_MASK);
        }

        clear_byte_and_advance(text);
        display_text_with_fullwidth_adjustment(message_start);
    }

    message_start = get_unused_text_buffer();
    clear_byte_and_advance(expand_text_control_codes(holy_beam_follow_up_message, message_start));
    display_text_with_fullwidth_adjustment(message_start);

    if (get_entity_effect_value(&body->creature, STATUS_CONFUSION) != 0) {
        end_actor_status_effects(body, STATUS_CONFUSION);
    }

    set_tile_flags_or_count_occupant(sprite->tile_x, sprite->tile_y, TILE_HOLY_BEAM);
    clear_item_slot(item);
    g_dungeon_status.activity_counts.parts.pending_action_count--;
    return 1;
}
