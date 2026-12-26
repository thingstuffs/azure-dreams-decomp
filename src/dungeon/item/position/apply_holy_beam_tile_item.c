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



   /* The entity sprite comes from the node before its body. */

   /* The effect receives an ActorRecord body. */

/* Creates an object at the entity position, updates its state, and decrements the global count. */
s32 apply_holy_beam_tile_item(ActorRecord *body, DungeonItemEntry *object_data, s16 action_type) {
    SpriteFrameState *entity;
    CentralChildEffectState *placed_effect;
    DungeonFloorObjectPosition *entries;
    ObjectNodeHeader *node;
    u8 *text;
    void *handle;
    s16 entry_index;

    if (body == dungeon_actor_ring_anchor) {
        ((PlayerRecord *)body)->pending_item_action = object_data;
        begin_mode_selected_item_action(body, &view_reference_entity, &reference_tile_object, body);
        return 0;
    }

    entity = NODE_HEADER(body)->sprite;
    node = create_central_and_child_effects(entity->tile_x,
                           entity->tile_y,
                           body->ground_height, 7, object_data->subtype);
    if (node == 0) {
        return 0;
    }

    play_sound_if_enabled(0x816);
    placed_effect = NODE_BODY(node);
    entry_index = place_floor_trap_at_tile(entity->tile_x,
                          entity->tile_y,
                          body->ground_height, TRAP_ID_HOLY_LIGHT, node);
    entries = dungeon_floor_object_positions;
    placed_effect->slot_index = entry_index;
    entries[entry_index].sprite_source = 0;

    handle = get_unused_text_buffer();
    text = write_text_byte_and_advance(SCRIPT_OP_CLEAR_TEXT_WINDOW, handle);

    if (action_type == 13) {
        text = write_status_prefix_bytes(expand_text_control_codes(holy_beam_period,
                    append_entity_display_text(body, expand_text_control_codes(holy_beam_after_item_name_text,
                        append_item_name_with_value(object_data, text)))));

        if (!(body->flags1C & ACTOR_PLAYER_SIDE) &&
            body->species < MONSTER_GHOSH) {
            update_map_cell_flags_with_item_limit(entity->tile_x,
                          entity->tile_y, TILE_OTHER_SIDE_COUNT_MASK);
            body->flags1C |= ACTOR_PLAYER_SIDE;
            cycle_map_cell_flags(entity->tile_x,
                          entity->tile_y, TILE_PLAYER_SIDE_COUNT_MASK);
        }

        clear_byte_and_advance(text);
        display_text_with_fullwidth_adjustment(handle);
    }

    handle = get_unused_text_buffer();
    clear_byte_and_advance(expand_text_control_codes(holy_beam_follow_up_message, handle));
    display_text_with_fullwidth_adjustment(handle);

    if (get_entity_effect_value(body, STATUS_CONFUSION) != 0) {
        clear_slots_of_type(body, STATUS_CONFUSION);
    }

    cycle_map_cell_flags(entity->tile_x, entity->tile_y, TILE_HOLY_BEAM);
    clear_item_slot(object_data);
    g_dungeon_status.activity_counts.parts.pending_action_count--;
    return 1;
}
