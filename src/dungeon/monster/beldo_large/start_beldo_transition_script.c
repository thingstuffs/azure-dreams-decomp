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
#include "dungeon/monster/ghosh.h"

/* Start Beldo's transition scene: queue its script, return the controller to update_beldo_large_turn and let
 * the familiars run. */
void start_beldo_transition_script(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *unused_sprite,
                                   ActorRecord *actor) {
    GameState *gs = GAME_STATE;
    s32 familiar_index;
    ObjectNodeHeader *familiar_node;
    ActorRecord *familiar;
    DungeonGlobalStatus *dungeon_status;

    dungeon_status = &g_dungeon_status;

    gs->log.head.flags |= LOG_SCRIPTED_SCENE;
    dungeon_status->activity_counts.parts.pending_action_count++;
    if (dungeon_status->pending_display_owner == NODE_HEADER(actor)) {
        dungeon_status->pending_display_owner = DISPLAY_OWNER_DONE(dungeon_status->pending_display_owner);
    }

    queue_pool_service_script(encounter_transition_pool_script);
    actor->creature.pending_turn_updates = 0;
    body->action_phase = 0;
    body->action_callback.handler = update_beldo_large_turn;

    for (familiar_index = 0; familiar_index < 2; familiar_index++) {
        familiar = dungeon_player_actor->actor.tail.player.familiars[familiar_index];
        if (familiar != NULL) {
            clear_actor_action_markers(familiar);
            familiar_node = NODE_HEADER(dungeon_player_actor->actor.tail.player.familiars[familiar_index]);
            *(u32 *)&familiar_node->update_callback |= NODE_CALLBACK_RUNS;
        }
    }
}
