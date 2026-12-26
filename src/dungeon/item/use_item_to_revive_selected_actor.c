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

struct DroppedObjectMotionBody;
/* Processes an entity action and updates the selected target or reports failure. */
s32 use_item_to_revive_selected_actor(ActorRecord *entity, DungeonItemEntry *action, s16 action_type,
    struct DroppedObjectMotionBody *thrown) {
    s32 target_index;
    s32 target_updated;
    DungeonItemEntry *selection;
    ActorRecord *target;

    target_updated = 0;
    if (action_type == 0xD) {
        return resolve_item_attack(action, thrown);
    }
    if (entity == dungeon_actor_ring_anchor) {
        ((PlayerRecord *)entity)->pending_item_action = action;
        begin_mode_selected_item_action(entity, &view_reference_entity, &reference_tile_object, entity);
        return 0;
    }
    if ((u32)entity < KSEG1_BASE) {
        display_item_status_message(entity, action, action_type);
        if (feed_actor_restore_mp(entity, entity_action_selectors[entity->species] & FEED_GAIN_MASK, 0) == 0) {
            place_actor_item(entity, action);
            return 1;
        }
        clear_item_slot(action);

        g_dungeon_status.activity_counts.parts.pending_action_count--;
        return 1;
    }
    selection = selected_item_record_alias.secondary_item;
    if (selection->kind == ITEM_KIND_FAMILIAR) {
        target_index = selection->flags & FAMILIAR_RECORD_MASK;
        if (target_index < 0x14) {
            target = familiar_record_slots[target_index];
            if (get_entity_effect_value(target, 0xE) != 0) {
                void *update_target;

                update_target = target;
                target->hp = (target->max_hp >> 1) + 1;
                target->flags1C &= ~ACTOR_OUT_OF_ACTION;
                apply_entity_effects(update_target);
                target_updated = 1;
                adjust_source_value_and_finalize(target, revive_message);
            }
        }
    }
    if (target_updated == 0) {
        display_formatted_context_message(revive_fallback_message);
    }
    clear_item_slot(action);

    g_dungeon_status.activity_counts.parts.pending_action_count--;
    return 1;
}
