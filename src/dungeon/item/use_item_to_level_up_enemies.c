#include "engine/entity.h"
#include "shared/actor_status_flags.h"
#include "shared/dungeon_item_entries.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_ids.h"
#include "shared/entity_action_selectors.h"
#include "shared/object_node.h"
#include "common.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"
#include "dungeon/item.h"
#include "dungeon/effect.h"

#include "shared/dungeon_floor.h"

#include "dungeon/player/item.h"
#include "dungeon/player/object.h"
#include "dungeon/actor.h"
#include "dungeon/item/message.h"
#include "dungeon/system.h"

struct DroppedObjectMotionBody;
#include "dungeon/player/state.h"
#include "dungeon/player/state/clear_slot_and_update_linked_state_api.h"


/* Uses the enemy level up item: enemies and confused or brainwashed allies gain a level, but none if the item's user
 * is level 99. */
s32 use_item_to_level_up_enemies(ActorRecord *target, DungeonItemEntry *action_id, s16 action_type,
    struct DroppedObjectMotionBody *action_param)
{
    ActorRecord *head;
    ActorRecord *node;

    if (action_type == 13) {
        return resolve_item_attack(action_id, action_param);
    }

    if (target == dungeon_player_actor) {
        ((PlayerRecord *)target)->pending_item_action = action_id;
        begin_mode_selected_item_action(target, &view_reference_entity, &reference_tile_object, target);
        return 0;
    }

    if ((u32)target < KSEG1_BASE) {
        display_actor_item_status_message(target, action_id);
        if (feed_actor_restore_mp(target, species_feed_gains[target->creature.species] & FEED_GAIN_MASK, action_id) == 0) {
            place_actor_item(target, action_id);
            return 1;
        }
    } else {
        create_view_color_flash(0x2020C0, 1);
        display_formatted_context_message(enemy_level_up_message);

        head = primary_actor_record;
        node = NODE_BODY(head->creature.next_actor_header);
        if (node != head) {
            do {
                /*
                 * BUG: the level cap below tests target, the original item user, instead of
                 * node. When Koh is level 99, this skips every otherwise eligible lower-level actor and
                 * still consumes the item. raise_entity_level tests the individual actor's level; this
                 * guard should do the same.
                 */
                if (((node->creature.state_flags & (ACTOR_CONFUSED | ACTOR_PLAYER_SIDE)) != ACTOR_PLAYER_SIDE ||
                     get_entity_effect_value(&node->creature, STATUS_BRAINWASH) != 0) &&
                    target->creature.level < 99) {
                    node->creature.experience = entity_level_thresholds[node->creature.level];
                    raise_entity_level(node, 0);
                    if ((NODE_HEADER(node)->sprite->flags & SPRITE_OFFSCREEN) == 0) {
                        s32 effect_id = POPUP_FLASHING | 3;
                        if (node->creature.property_flags & ACTOR_BASE_PLAYER_SIDE) {
                            effect_id = POPUP_FLASHING | 2;
                        }
                        create_actor_value_popup(effect_id, node, POPUP_LABEL_LEVEL_UP, 1);
                    }
                }
                node = NODE_BODY(node->creature.next_actor_header);
            } while (node != head);
        }
    }

    clear_item_slot(action_id);
    g_dungeon_status.activity_counts.parts.pending_action_count--;
    return 1;
}
