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


/* Uses an attack item: raises attack by 1 if it is not lowered, and restores 1 point of lowered attack. The player's
 * use is deferred. */
s32 use_item_to_increase_attack(ActorRecord *entity, DungeonItemEntry *action_id, s16 action_param)
{
    u32 progress_value;
    u8 progress;
    u8 completion_count;

    if (entity == dungeon_player_actor) {
        ((PlayerRecord *)entity)->pending_item_action = action_id;
        begin_player_eating(entity, &view_reference_entity, &reference_tile_object, entity);
        return 0;
    }

    if ((u32)entity < KSEG1_BASE) {
        show_item_feeding_or_hit_message(entity, action_id, action_param);
        if (feed_actor_restore_mp(
                entity, (species_feed_gains[entity->creature.species] >> FEED_MEDICINE_SHIFT) & FEED_GAIN_MASK, 0) == 0) {
            place_actor_item(entity, action_id);
            return 1;
        }
    }

    if (entity->creature.current_attack == entity->creature.base_attack) {
        completion_count = entity->creature.attack;
        if (completion_count < 0xFF) {
            entity->creature.attack = completion_count + 1;
            apply_entity_effects(&entity->creature);
        }
    }

    progress = entity->creature.current_attack;
    progress_value = progress & 0xFF;
    if (progress_value < 0xFF && progress_value < entity->creature.base_attack) {
        entity->creature.current_attack = progress + 1;
    }

    if (entity->creature.property_flags & ACTOR_PARTY_MEMBER) {
        display_message_after_actor_name(entity, attack_increase_message);
    }
    create_colored_effect_with_sound(NODE_HEADER(entity), 0x2020F0, 0x616);
    clear_item_slot(action_id);
    g_dungeon_status.activity_counts.parts.pending_action_count--;
    return 1;
}
