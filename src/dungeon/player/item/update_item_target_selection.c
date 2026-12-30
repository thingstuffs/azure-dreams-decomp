#include "shared/dungeon_actor_callbacks.h"
#include "dungeon/player/input.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "common.h"
#include "shared/tile_object.h"
#include "dungeon/menu/state.h"
#include "dungeon/effect/screen.h"
#include "dungeon/player/item.h"
#include "shared/actor_status_flags.h"
#include "shared/object_node_flags.h"

enum ItemTargetPhase {
    ITEM_TARGET_OPEN = 0,
    ITEM_TARGET_WAIT = 1,
    ITEM_TARGET_RESTORE_INPUT = 2,
};

/* Open the item target selector. When it is marked for removal, clear the request and restore normal or carrying
 * input. */
void update_item_target_selection(PlayerRecord *player, ObjectPosition *unused_position,
                                  SpriteFrameState *unused_sprite, ActorRecord *actor) {
    ObjectNodeHeader *target_selector;

    switch (player->actor.action_phase) {
    case ITEM_TARGET_OPEN:
        target_selector = create_item_target_selector(selected_item_record_alias.subject.item);
        player->wait_object = target_selector;
        if (target_selector == NULL) {
            break;
        }
        player->actor.action_phase++;
    /* fallthrough */
    case ITEM_TARGET_WAIT:
        target_selector = player->wait_object;
        if (target_selector->flags & NODE_REMOVE) {
            player->wait_object = NULL;
            player->actor.action_phase++;
        }
        break;
    case ITEM_TARGET_RESTORE_INPUT:
        selected_item_record_alias.request = MENU_REQUEST_NONE;
        if (actor->creature.state_flags & ACTOR_CARRYING) {
            player->actor.action_callback.player_handler = handle_carrying_player_input;
        } else {
            player->actor.action_callback.player_handler = handle_player_input;
        }
        break;
    }
}
