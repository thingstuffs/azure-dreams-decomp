#include "engine/entity.h"
#include "dungeon/actor/status.h"
#include "shared/entity_action_selectors.h"
#include "shared/dungeon_item_entries.h"
#include "shared/item_ids.h"
#include "common.h"
#include "shared/tile_object.h"
#include "dungeon/menu/state.h"
#include "shared/entity_objects.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"
#include "dungeon/player/item.h"
#include "dungeon/system.h"
#include "dungeon/player/state.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/item/message.h"

#include "shared/dungeon_floor.h"
#include "dungeon/player/familiar_record.h"
#include "shared/actor_status_flags.h"
#include "shared/game_state.h"
#include "dungeon/player.h"
#include "shared/actor_status_ids.h"

struct DroppedObjectMotionBody;
/* Handles item attacks, player use and feeding. For revival, consumes the item and either restores the selected
 * familiar to half its maximum HP plus one or shows the failure message. */
s32 use_item_to_revive_selected_actor(ActorRecord *entity, DungeonItemEntry *item, s16 action_type,
                                      struct DroppedObjectMotionBody *thrown) {
    s32 target_index;
    s32 target_updated;
    DungeonItemEntry *selection;
    ActorRecord *target;

    target_updated = 0;
    if (action_type == ITEM_ACTION_THROW_HIT) {
        return resolve_item_attack(item, thrown);
    }
    if (entity == &dungeon_player_actor->actor) {
        dungeon_player_actor->pending_item_action = item;
        begin_mode_selected_item_action(entity, &view_reference_entity, &reference_tile_object, entity);
        return 0;
    }
    if (!ITEM_TARGET_IS_RESUMED(entity)) {
        show_item_feeding_or_hit_message(entity, item, action_type);
        if (feed_actor_restore_mp(entity, species_feed_gains[entity->creature.species] & FEED_GAIN_MASK, NULL) == 0) {
            place_actor_item(entity, item);
            return 1;
        }
        clear_item_slot(item);

        g_dungeon_status.activity_counts.parts.pending_action_count--;
        return 1;
    }
    selection = selected_item_record_alias.secondary_item;
    if (selection->kind == ITEM_KIND_FAMILIAR) {
        target_index = selection->flags & FAMILIAR_RECORD_MASK;
        if (target_index < FAMILIAR_RECORD_COUNT) {
            target = familiar_record_slots[target_index];
            if (get_entity_effect_value(&target->creature, STATUS_DEFEATED) != 0) {
                ActorRecord *update_target;

                update_target = target;
                target->creature.hp = (target->creature.max_hp >> 1) + 1;
                target->creature.state_flags &= ~ACTOR_OUT_OF_ACTION;
                apply_entity_effects(&update_target->creature);
                target_updated = 1;
                display_message_after_actor_name(target, revive_message);
            }
        }
    }
    if (target_updated == 0) {
        display_formatted_context_message(revive_fallback_message);
    }
    clear_item_slot(item);

    g_dungeon_status.activity_counts.parts.pending_action_count--;
    return 1;
}
