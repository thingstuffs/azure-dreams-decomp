#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/entity.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/monster/golem.h"
#include "dungeon/actor/status.h"
#include "dungeon/actor.h"
#include "dungeon/effect.h"
#include "dungeon/player/object.h"
#include "shared/object_node.h"
#include "dungeon/data.h"
#include "shared/actor_action_flags.h"
#include "dungeon/effect/camera_follow.h"



/* Starts the charge once no action is pending. Returns 0 when it started and -1 otherwise. */
s32 begin_golem_charge(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity) {
    entity->movement_queue_state &= PATH_LENGTH_MASK;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE)) {
        if ((entity->action_flags & ACTOR_ACTION_PENDING) || !(g_dungeon_status.flags & TURN_PLAYER_STEP)) {
            if (try_claim_dungeon_action_slot(entity) == 0) {
                apply_camera_offset_and_select_target(NODE_HEADER(entity), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
                if (try_claim_dungeon_action_slot(entity) == 0) {
                    body->action_id = GOLEM_STATE_CHARGE;
                    body->action_phase = 0;
                    body->action_callback.handler = 0;
                    sprite->frameTable = golem_charge_direction_frames;
                    select_sprite_entry(sprite, golem_charge_direction_frames[VIEW_DIRECTION(entity->facing)], 0);
                    advance_status_timers(entity);
                    entity->pending_turn_updates--;
                    return 0;
                }
            }
        }
    }
    return -1;
}
