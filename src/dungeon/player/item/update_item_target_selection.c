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

/* Starts an operation, waits for completion, then selects the next action from context flags. */
void update_item_target_selection(PlayerRecord *state, ObjectPosition *unused_1, SpriteFrameState *unused_2, ActorRecord *context)
{
    ObjectNodeHeader *operation;

    switch (state->actor.action_phase) {
    case ITEM_TARGET_OPEN:
        operation = create_item_target_selector(selected_item_record_alias.item);
        state->wait_object = operation;
        if (operation == 0) {
            break;
        }
        state->actor.action_phase++;
    /* fallthrough */
    case ITEM_TARGET_WAIT:
        operation = state->wait_object;
        if (operation->flags & NODE_REMOVE) {
            state->wait_object = 0;
            state->actor.action_phase++;
        }
        break;
    case ITEM_TARGET_RESTORE_INPUT:
        selected_item_record_alias.request = 0;
        if (context->flags1C & ACTOR_CARRYING) {
            state->actor.unk_8C.handler = handle_carrying_player_input;
        } else {
            state->actor.unk_8C.handler = handle_player_input;
        }
        break;
    }
}
