#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/monster/common/begin_monster_hop_with_two_frame_windup.h"
#include "shared/sprite_frame_state.h"

/*
 * Sets ACTOR_STATE_HOP_TO_TILE, clears its phase, sets action_count to two, and selects a camera-relative
 * eight-way entry from noise_hop_start_direction_frames.
 */
void begin_monster_hop_with_two_frame_windup(ActorRecord *body, ObjectPosition *unused_position,
                                             SpriteFrameState *sprite, ActorRecord *actor) {
    body->action_id = ACTOR_STATE_HOP_TO_TILE;
    body->action_phase = ACTOR_HOP_TAKE_OFF;
    body->action_count = 2;
    SELECT_VIEW_FRAMES(sprite, noise_hop_start_direction_frames, actor->creature.facing);
}
