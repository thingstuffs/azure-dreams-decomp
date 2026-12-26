#include "shared/actor_property_flags.h"
#include "shared/dungeon_item_entries.h"
#include "shared/entity_action_selectors.h"
#include "common.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"

#include "dungeon/player/item.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/system.h"
#include "dungeon/player/state.h"
#include "engine/entity.h"
#include "dungeon/effect/shade.h"

#include "shared/dungeon_floor.h"

/* Updates entity state and progress counters, then triggers the associated effects. */
s32 use_item_to_increase_defense(ActorRecord *entity, DungeonItemEntry *update_value, s16 update_mode)
{
    u32 progress_value;
    u8 progress;
    u8 completion_count;

    if (entity == dungeon_actor_ring_anchor) {
        ((PlayerRecord *)entity)->pending_item_action = update_value;
        begin_deferred_item_action(entity, &view_reference_entity, &reference_tile_object, entity);
        return 0;
    }

    if ((u32)entity < KSEG1_BASE) {
        display_item_status_message(entity, update_value, update_mode);
        if (feed_actor_restore_mp(
                entity, (entity_action_selectors[entity->species] >> FEED_MEDICINE_SHIFT) & FEED_GAIN_MASK, 0) == 0) {
            place_actor_item(entity, update_value);
            return 1;
        }
    }

    if (entity->current_defense == entity->base_defense) {
        completion_count = entity->defense;
        if (completion_count < 0xFF) {
            entity->defense = completion_count + 1;
            apply_entity_effects(entity);
        }
    }

    progress = entity->current_defense;
    progress_value = progress & 0xFF;
    if (progress_value < 0xFF && progress_value < entity->base_defense) {
        entity->current_defense = progress + 1;
    }

    if (entity->flags14 & ACTOR_PARTY_MEMBER) {
        adjust_source_value_and_finalize(entity, defense_increase_message);
    }
    create_colored_effect_with_sound(NODE_HEADER(entity), 0x20F020, 0x616);
    clear_item_slot(update_value);
    g_dungeon_status.activity_counts.parts.pending_action_count--;
    return 1;
}
