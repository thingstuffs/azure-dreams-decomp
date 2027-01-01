#include "dungeon/player/actor_sprite_sources.h"
#include "common.h"
#include "slus.h"
#include "shared/game_work.h"
#include "dungeon/actor/motion.h"
#include "dungeon/system.h"
#include "dungeon/player/action_handlers_data.h"

/* Start the player's frog jump with the view-relative facing animation and jump sound. Clear the grounded flag and
 * set a two-tick delay. */
void begin_player_frog_jump(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                            ActorRecord *actor) {
    body->action_id = PLAYER_STATE_FROG_JUMP;
    body->action_phase = FROG_JUMP_WAIT;
    body->action_callback.handler = NULL;
    sprite->frameTable = player_frog_jump_direction_frames;
    select_record_entry_and_value(sprite,
                                  player_frog_jump_direction_frames[VIEW_DIRECTION(actor->creature.facing)], 0);
    play_sound_if_enabled(AUDIO_JUMP);
    body->action_timer = 2;
    body->action_work.player.input_flags &= ~PLAYER_ON_GROUND;
}
