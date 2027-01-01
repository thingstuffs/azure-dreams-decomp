#include "engine/graphics/select_sprite_entry_api.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "dungeon/monster/glacier.h"
#include "dungeon/data.h"
#include "dungeon/actor/state_ids.h"

/* Starts a hop to a tile: sets that action, makes the sprite wider and lower, and selects the frames for the start of
 * the hop. */
void begin_glacier_hop_to_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor) {
    body->action_id = ACTOR_STATE_HOP_TO_TILE;
    body->action_phase = ACTOR_HOP_TAKE_OFF;
    sprite->scale_x = ONE * 5 / 4;
    sprite->scale_y = ONE * 3 / 4;
    SELECT_VIEW_FRAMES(sprite, glacier_hop_start_frames, actor->creature.facing);
}
