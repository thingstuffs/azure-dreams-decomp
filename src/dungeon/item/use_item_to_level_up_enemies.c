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
#include "dungeon/player.h"

/* On resumed use, a user at level 99 blocks all gains. Otherwise try to raise enemies and confused or
 * brainwashed allies by one level. A visible actor already at 99 can still get the level-up popup. */
s32 use_item_to_level_up_enemies(ActorRecord *target, DungeonItemEntry *item, s16 action_type,
                                 struct DroppedObjectMotionBody *thrown) {
    ActorRecord *head;
    ActorRecord *node;

    if (action_type == ITEM_ACTION_THROW_HIT) {
        return resolve_item_attack(item, thrown);
    }

    if (target == &dungeon_player_actor->actor) {
        dungeon_player_actor->pending_item_action = item;
        begin_mode_selected_item_action(target, &view_reference_entity, &reference_tile_object, target);
        return 0;
    }

    if (!ITEM_TARGET_IS_RESUMED(target)) {
        display_actor_item_status_message(target, item);
        if (feed_actor_restore_mp(target, species_feed_gains[target->creature.species] & FEED_GAIN_MASK, item) == 0) {
            place_actor_item(target, item);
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
                    target->creature.level < ACTOR_LEVEL_MAX) {
                    node->creature.experience = entity_level_thresholds[node->creature.level];
                    raise_entity_level(node, LEVEL_UP_NO_MESSAGE);
                    if ((NODE_HEADER(node)->sprite->flags & SPRITE_OFFSCREEN) == 0) {
                        s32 popup_flags = POPUP_FLASHING | POPUP_PALETTE_DAMAGE;
                        if (node->creature.property_flags & ACTOR_BASE_PLAYER_SIDE) {
                            popup_flags = POPUP_FLASHING | POPUP_PALETTE_PLAYER_SIDE;
                        }
                        create_actor_value_popup(popup_flags, node, POPUP_LABEL_LEVEL_UP, POPUP_SHRINK_OUT);
                    }
                }
                node = NODE_BODY(node->creature.next_actor_header);
            } while (node != head);
        }
    }

    clear_item_slot(item);
    g_dungeon_status.activity_counts.parts.pending_action_count--;
    return 1;
}
