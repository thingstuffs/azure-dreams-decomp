#include "script_symbols.h"
#include "shared/entity_action_selectors.h"
#include "shared/game_state.h"
#include "shared/entity.h"
#include "shared/dungeon_item_entries.h"
#include "dungeon/item.h"
#include "common.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"
#include "dungeon/actor/action_control_dispatch_g00352.h"



#include "dungeon/data.h"

#include "dungeon/player/item.h"
#include "dungeon/effect/screen.h"
#include "dungeon/actor.h"
#include "dungeon/system.h"
#include "engine/runtime.h"
#include "dungeon/item/message.h"

struct DroppedObjectMotionBody;
#include "dungeon/player/state.h"
#include "dungeon/player/state/clear_slot_and_update_linked_state_api.h"
#include "script_symbols.h"

/* Uses a Wind Crystal: casts return magic (barred on floor 40 of the story dungeon before the ending), or a monster
 * eats it, or thrown it attacks. */
s32 use_wind_crystal_to_return(ActorRecord *entity, DungeonItemEntry *event, s16 target_type,
    struct DroppedObjectMotionBody *target_record) {
    SpriteFrameState *entity_info;

    if (target_type == 0xD) {
        return resolve_item_attack(event, target_record);
    }
    if (entity == dungeon_player_actor) {
        ((PlayerRecord *)entity)->pending_item_action = event;
        begin_mode_selected_item_action(entity, &view_reference_entity, &reference_tile_object, 0);
        return 0;
    }
    if ((u32)entity < KSEG1_BASE) {
        display_actor_item_status_message(entity, event);
        if (feed_actor_restore_mp(entity, species_feed_gains[entity->creature.species] & FEED_GAIN_MASK, event) == 0) {
            place_actor_item(entity, event);
            return 1;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
    } else {
        if (GAME_STATE->dungeon_mode_state == DUNGEON_MODE_STORY && current_dungeon_floor == DUNGEON_TOP_FLOOR && test_resident_bit(F_end_ending) == 0) {
            display_formatted_context_message(return_magic_floor_restriction_message);
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            clear_item_slot(event);
            return 1;
        }
        entity_info = NODE_HEADER(entity)->sprite;
        if (create_five_point_effect(entity_info->tile_x, entity_info->tile_y,
                          entity->creature.ground_height, return_effect_sprite_source,
                          0x2800, 0x208020, begin_return_magic_for_player_and_familiars) == 0) {
            return 0;
        }
        display_formatted_context_message(return_magic_cast_message);
        g_dungeon_status.activity_counts.parts.pending_action_count++;
    }
    clear_item_slot(event);
    return 1;
}
