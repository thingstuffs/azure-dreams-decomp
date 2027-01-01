#include "shared/entity.h"
#include "common.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "dungeon/monster/manoeva.h"
#include "dungeon/monster/manoeva/direction_frames.h"
#include "dungeon/actor/state_ids.h"

struct SpriteFrameState;

// Initializes state and applies a table value selected by the combined indices.
void begin_manoeva_hop_to_tile(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                               ActorRecord *actor) {
    body->action_id = ACTOR_STATE_HOP_TO_TILE;
    body->action_phase = ACTOR_HOP_TAKE_OFF;
    body->action_count = 3;
    SELECT_VIEW_FRAMES(sprite, manoeva_hop_start_direction_frames, actor->creature.facing);
}
