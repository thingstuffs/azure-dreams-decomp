#include "shared/entity.h"
#include "shared/game_state.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/sys_flags.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"
#include "dungeon/monster/beldo_large.h"
#include "engine/object.h"
#include "dungeon/data.h"
#include "shared/action_log_codes.h"


/* Start Beldo's transition scene: queue its script, return the controller to update_multi_form_actor_control and let
 * the familiars run. */
void start_beldo_transition_script(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *unused_sprite, ActorRecord *actor)
{
    GameState *gs = GAME_STATE;
    s32 object_index;
    ObjectNodeHeader *object_header;
    ActorRecord *object;
    DungeonGlobalStatus *state;

    state = &g_dungeon_status;

    gs->log.head.flags = gs->log.head.flags | LOG_SCRIPTED_SCENE; state->activity_counts.parts.pending_action_count++;
    if (state->pending_display_owner == NODE_HEADER(actor)) {
        state->pending_display_owner = DISPLAY_OWNER_DONE(state->pending_display_owner);
    }

    queue_pool_service_script(encounter_transition_pool_script);
    actor->creature.pending_turn_updates = 0;
    body->action_phase = 0;
    body->action_callback.handler = update_multi_form_actor_control;

    for (object_index = 0; object_index < 2; object_index++) {
        object = dungeon_player_actor->tail.player.familiars[object_index];
        if (object != 0) {
            func_80164BA4(object);
            object_header = NODE_HEADER(dungeon_player_actor->tail.player.familiars[object_index]);
            *(u32 *)&object_header->update_callback |= NODE_CALLBACK_RUNS;
        }
    }
}
