#include "shared/dungeon_status.h"
#include "dungeon/item.h"
#include "shared/actor_property_flags.h"
#include "shared/dungeon_item_entries.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_status_ids.h"
#include "shared/entity_action_selectors.h"
#include "common.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "dungeon/item/message.h"
#include "dungeon/system.h"
#include "dungeon/actor/status.h"
#include "dungeon/player/state.h"
#include "dungeon/item/effect.h"
#include "engine/entity.h"

#include "dungeon/player/item.h"
#include "dungeon/actor.h"
#include "shared/object_node.h"
#include "dungeon/data.h"
#include "dungeon/effect.h"

/* Defer player use and drop refused items. Otherwise cure poison and consume the item. Show a message for an
 * unpoisoned party member. */
s32 use_item_to_cure_poison(ActorRecord *entity, DungeonItemEntry *item, s16 action) {
    if (entity == &dungeon_player_actor->actor) {
        dungeon_player_actor->pending_item_action = item;
        begin_player_eating(entity, &view_reference_entity, &reference_tile_object, entity);
        return 0;
    }
    if (!ITEM_TARGET_IS_RESUMED(entity)) {
        show_item_feeding_or_hit_message(entity, item, action);
        if (feed_actor_restore_mp(
                entity, (species_feed_gains[entity->creature.species] >> FEED_MEDICINE_SHIFT) & FEED_GAIN_MASK, NULL) ==
            0) {
            place_actor_item(entity, item);
            return 1;
        }
    }
    create_timed_paired_particle_emitter(NODE_HEADER(entity)->position, POISON_PARTICLE_RGB, entity);
    if ((entity->creature.property_flags & ACTOR_PARTY_MEMBER) && !(entity->creature.state_flags & ACTOR_POISONED)) {
        void *message;
        void *end;

        end = get_unused_text_buffer();
        message = end;
        end = expand_text_control_codes(poison_cure_text, end);
        clear_byte_and_advance(end);
        display_text_with_fullwidth_adjustment(message);
    }
    end_actor_status_effects(entity, STATUS_POISON);
    clear_item_slot(item);
    g_dungeon_status.activity_counts.parts.pending_action_count--;
    return 1;
}
