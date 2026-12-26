#include "shared/actor_property_flags.h"
#include "shared/entity.h"
#include "shared/dungeon_item_entries.h"
#include "shared/entity_action_selectors.h"
#include "common.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"
#include "dungeon/system.h"
#include "dungeon/actor/status.h"
#include "dungeon/player/state.h"

#include "shared/dungeon_floor.h"
#include "shared/object_node.h"

#include "dungeon/player/item.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "engine/entity.h"
#include "shared/audio_commands.h"

/* Apply the level-down item effect to an entity and finish item use. */
s32 use_item_to_lower_attack(ActorRecord *entity, DungeonItemEntry *item, s16 action)
{
    if (entity == dungeon_actor_ring_anchor) {
        ((PlayerRecord *)entity)->pending_item_action = item;
        begin_deferred_item_action(entity, &view_reference_entity, &reference_tile_object, entity);
        return 0;
    }

    if ((u32)entity < KSEG1_BASE) {
        display_item_status_message(entity, item, action);
        if (feed_actor_restore_mp(entity, (entity_action_selectors[entity->species] >> FEED_MEDICINE_SHIFT) & FEED_GAIN_MASK, 0) == 0) {
            place_actor_item(entity, item);
            return 1;
        }
    }

    if (entity->current_attack >= 2) {
        play_sound_if_enabled(AUDIO_HARM);
        entity->current_attack--;
        apply_entity_effects(entity);
        if (entity->flags14 & ACTOR_PARTY_MEMBER) {
            adjust_source_value_and_finalize(entity, attack_decrease_message);
        }
    }

    clear_item_slot(item);
    g_dungeon_status.activity_counts.parts.pending_action_count--;
    return 1;
}
