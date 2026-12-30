#include "common.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "dungeon/actor/status.h"
#include "dungeon/actor.h"
#include "dungeon/effect.h"
#include "dungeon/monster/blume.h"
#include "dungeon/player/object.h"
#include "dungeon/monster/blume/directional_action_frames.h"

struct SpriteFrameState;
#include "modules/dungeon_engine_tile_map_fragment_b5d50.h"
#include "shared/gpu_packets.h"
#include "dungeon/effect/camera_follow.h"

/* With the action slot, start Blume's brainwash pose and look one tile ahead for a target less than 64 height units
 * from Blume. */
void begin_blume_brainwash(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 direction;

    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && (try_claim_dungeon_action_slot(actor) == 0)) {
        apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
        if (try_claim_dungeon_action_slot(actor) == 0) {
            body->action_id = BLUME_STATE_BRAINWASH;
            body->action_callback.handler = NULL;
            body->action_phase = 0;
            sprite->frameTable = blume_target_action_direction_frames;
            select_sprite_entry(sprite,
                                *(blume_target_action_direction_frames + VIEW_DIRECTION(actor->creature.facing)),
                                0);
            advance_status_timers(actor);
            actor->creature.pending_turn_updates--;
            direction = FACING_DIRECTION(actor->creature.facing);
            actor->creature.target =
                find_eligible_actor_at_tile_and_height(actor,
                                                       (sprite->tile_x + (u16)dir_step_x[direction]) & 0xFFFF,
                                                       (sprite->tile_y + (u16)dir_step_y[direction]) & 0xFFFF,
                                                       actor->creature.ground_height);
        }
    }
}
