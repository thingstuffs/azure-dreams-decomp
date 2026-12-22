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



/* Initialize the entity's action state and directional animation when allowed. */
s32 initialize_directional_animation_action(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity) {
    entity->movement_queue_state &= 0x7F;
    if (!(g_dungeon_status.flags & 0x2000)) {
        if ((entity->action_flags & ACTOR_ACTION_PENDING) || !(g_dungeon_status.flags & 8)) {
            if (try_claim_dungeon_action_slot(entity) == 0) {
                apply_camera_offset_and_select_target(NODE_HEADER(entity), position, 8, 0x300);
                if (try_claim_dungeon_action_slot(entity) == 0) {
                    body->action_id = GOLEM_STATE_CHARGE;
                    body->action_phase = 0;
                    body->action_callback.handler = 0;
                    sprite->frameTable = golem_action_24_direction_frames;
                    select_sprite_entry(sprite, golem_action_24_direction_frames[VIEW_DIRECTION(entity->facing)], 0);
                    advance_status_timers(entity);
                    entity->pending_turn_updates--;
                    return 0;
                }
            }
        }
    }
    return -1;
}
