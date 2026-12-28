#include "shared/entity_action_selectors.h"
#include "dungeon/effect/sprite/ribbon_entries.h"
#include "shared/entity.h"
#include "shared/dungeon_item_entries.h"
#include "common.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/system.h"
#include "dungeon/actor/status.h"
#include "dungeon/effect/screen.h"
#include "dungeon/actor.h"
#include "dungeon/item/message.h"
#include "dungeon/player/item.h"
#include "dungeon/item.h"
#include "dungeon/item/position.h"






struct DroppedObjectMotionBody;
#include "dungeon/player/state.h"
#include "dungeon/player/state/clear_slot_and_update_linked_state_api.h"
#include "shared/dungeon_floor.h"

/* Uses the flame circle item: starts the circle that calls a Salaman. A monster eats it instead, and thrown it
 * attacks. */
s32 use_item_to_summon_salaman(ActorRecord *actor, DungeonItemEntry *item, s16 operation,
    struct DroppedObjectMotionBody *thrown) {
    SpriteFrameState *object_data;
    s32 result;

    if (operation == 0xD) {
        return resolve_item_attack(item, thrown);
    }
    if (actor == dungeon_player_actor) {
        ((PlayerRecord *)actor)->pending_item_action = item;
        begin_mode_selected_item_action(actor, &view_reference_entity, &reference_tile_object, 0);
        return 0;
    }
    if ((u32)actor < KSEG1_BASE) {
        display_actor_item_status_message(actor, item);
        if (feed_actor_restore_mp(actor, species_feed_gains[actor->creature.species] & FEED_GAIN_MASK, item) == 0) {
            place_actor_item(actor, item);
            return 1;
        }

        g_dungeon_status.activity_counts.parts.pending_action_count--;
    } else {
        object_data = NODE_HEADER(actor)->sprite;
        if (create_five_point_effect(object_data->tile_x, object_data->tile_y, actor->creature.ground_height,
            ribbon_sprite_entries, 0x5000, 0x202080, &spawn_salaman_on_player_tile) == 0) {
            result = 0;
            return result;
        }
        display_formatted_context_message(flame_circle_message);
    }
    clear_item_slot(item);
    result = 1;
    return result;
}
