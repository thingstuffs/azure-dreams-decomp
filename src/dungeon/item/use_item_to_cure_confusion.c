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
#include "shared/dungeon_status.h"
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

/* Applies an entity update and handles its follow-up effects and state count. */
s32 use_item_to_cure_confusion(ActorRecord *entity, DungeonItemEntry *item, s16 action) {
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
    create_timed_paired_particle_emitter(NODE_HEADER(entity)->position, 0xC02020, entity);
    if ((entity->flags14 & ACTOR_PARTY_MEMBER) && !(entity->flags1C & ACTOR_CONFUSED)) {
        void *message;
        void *end;

        end = get_unused_text_buffer();
        message = end;
        end = expand_text_control_codes(confusion_cure_text, end);
        clear_byte_and_advance(end);
        display_text_with_fullwidth_adjustment(message);
    }
    clear_slots_of_type(entity, STATUS_CONFUSION);
    clear_item_slot(item);
    g_dungeon_status.activity_counts.parts.pending_action_count--;
    return 1;
}
