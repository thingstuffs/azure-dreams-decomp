#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "dungeon/monster/saber.h"
#include "engine/graphics.h"
#include "dungeon/actor/state_ids.h"

struct SpriteFrameState;

/* Start an uphill hop. Show the first frames for the actor's facing and clear its height offset, vertical speed
 * and fall ticks. */
void begin_monster_hop_to_tile_from_ground(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                           ActorRecord *actor) {
    body->action_id = ACTOR_STATE_HOP_TO_TILE;
    body->action_phase = ACTOR_HOP_TAKE_OFF;
    sprite->frameTable = saber_hop_start_frames;
    select_sprite_entry(sprite, saber_hop_start_frames[VIEW_DIRECTION(actor->creature.facing)], 0);
    body->height_offset.v = 0;
    position->velocity_z.v = 0;
    body->fall_ticks = 0;
}
