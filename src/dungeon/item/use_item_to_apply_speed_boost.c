#include "shared/actor_property_flags.h"
#include "shared/dungeon_item_entries.h"
#include "shared/actor_status_ids.h"
#include "shared/entity_action_selectors.h"
#include "common.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"

#include "dungeon/player/item.h"
#include "dungeon/actor/status.h"
#include "dungeon/system.h"
#include "dungeon/player/state.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/effect/shade.h"

struct Owner_800A48F0;
#include "shared/dungeon_floor.h"


/* Uses a speed item: raises agility by 1 and hastens the target for 8 turns. The player's use is deferred; a refused
 * item is dropped. */
s32 use_item_to_apply_speed_boost(ActorRecord *entity, DungeonItemEntry *event_id, s16 event_param) {
    u8 update_count;

    if (entity == dungeon_player_actor) {
        ((PlayerRecord *)entity)->pending_item_action = event_id;
        begin_player_eating(entity, &view_reference_entity, &reference_tile_object, entity);
        return 0;
    }
    if ((u32)entity < KSEG1_BASE) {
        show_item_feeding_or_hit_message(entity, event_id, event_param);
        if (feed_actor_restore_mp(entity, (species_feed_gains[entity->creature.species] >> FEED_MEDICINE_SHIFT) & FEED_GAIN_MASK, 0) == 0) {
            place_actor_item(entity, event_id);
            return 1;
        }
    }
    update_count = entity->creature.agility;
    if (update_count < 0xFFU) {
        entity->creature.agility = update_count + 1;
    }
    set_or_clear_actor_status_slot(entity, STATUS_SPEED, 8);
    if (entity->creature.property_flags & ACTOR_PARTY_MEMBER) {
        display_message_after_actor_name(entity, speed_boost_message);
    }
    create_colored_effect_with_sound(NODE_HEADER(entity), 0xF02020, 0x616);
    clear_item_slot(event_id);
    g_dungeon_status.activity_counts.parts.pending_action_count--;
    return 1;
}

