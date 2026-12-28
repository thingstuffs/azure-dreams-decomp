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
#include "dungeon/system.h"
#include "dungeon/actor/status.h"
#include "dungeon/player/state.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/effect/shade.h"

#include "shared/dungeon_floor.h"


/* Uses a luck item: raises luck by 1 up to 255. The player's use is deferred (returns 0); a refused item is dropped. */
s32 use_item_to_increase_luck(ActorRecord *entity, DungeonItemEntry *event, s16 event_type) {
    u8 entity_count;

    if (entity == dungeon_player_actor) {
        ((PlayerRecord *)entity)->pending_item_action = event;
        begin_player_eating(entity, &view_reference_entity, &reference_tile_object, entity);
        return 0;
    }
    if ((u32)entity < KSEG1_BASE) {
        show_item_feeding_or_hit_message(entity, event, event_type);
        if (feed_actor_restore_mp(entity, (species_feed_gains[entity->creature.species] >> FEED_MEDICINE_SHIFT) & FEED_GAIN_MASK, 0) == 0) {
            place_actor_item(entity, event);
            return 1;
        }
    }
    entity_count = entity->creature.luck;
    if (entity_count < 0xFFU) {
        entity->creature.luck = entity_count + 1;
        if (entity->creature.property_flags & ACTOR_PARTY_MEMBER) {
            display_message_after_actor_name(entity, luck_increase_message);
        }
    }
    create_colored_effect_with_sound(NODE_HEADER(entity), 0x202020, 0x616);
    clear_item_slot(event);

    g_dungeon_status.activity_counts.parts.pending_action_count--;
    return 1;
}
