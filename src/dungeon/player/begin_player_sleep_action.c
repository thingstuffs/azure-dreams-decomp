#include "common.h"
#include "shared/game_work.h"
#include "shared/entity.h"
#include "dungeon/player.h"
#include "engine/graphics.h"
#include "dungeon/actor/state_ids.h"
#include "shared/actor_status_flags.h"

/* Resets the player's sleep action state and installs the directional sleep animation. */
void begin_player_sleep_action(PlayerRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                               ActorRecord *entity) {
    ActorRecord *actor = &body->actor;
    /* The shared data pointer is kept in the local sleep_frames to match the original. */
    u8 *sleep_frames;
    s32 paralysis_mask;

    actor->action_id = ACTOR_STATE_ASLEEP;
    actor->action_phase = PLAYER_SLEEP_BEGIN;
    actor->action_callback.handler = NULL;
    actor->action_timer = 0;
    clear_player_linked_action_flags();
    paralysis_mask = ~ACTOR_PARALYZED;
    /* paralysis_mask is set before sleep_frames is loaded because the original does it in this order. */
    sleep_frames = player_sleep_direction_frames;
    entity->creature.state_flags &= paralysis_mask;
    sprite->frameTable = sleep_frames;
    set_sprite_animation_frame(sprite, sleep_frames[VIEW_DIRECTION(entity->creature.facing)], 0, PLAYER_SPRITE_SLOT);
}
