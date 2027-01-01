#include "dungeon/player.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/game_work.h"
#include "engine/graphics.h"
#include "dungeon/system.h"
#include "dungeon/data.h"
#include "shared/actor_status_flags.h"
#include "dungeon/player/action_handlers_data.h"
#include "shared/audio_commands.h"

/* Start the player's jump with its sound and show a frame for the facing; while carrying something, mark the current
 * animation as ended instead of changing frames. */
void begin_player_jump(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                       ActorRecord *actor) {
    body->action_id = PLAYER_STATE_JUMP;
    body->action_phase = PLAYER_JUMP_TAKE_OFF;
    body->action_callback.handler = NULL;
    if (actor->creature.state_flags & ACTOR_CARRYING) {
        sprite->flags |= SPRITE_ANIM_ENDED;
    } else {
        sprite->frameTable = actor_attack_frames;
        set_sprite_animation_frame(sprite, actor_attack_frames[VIEW_DIRECTION(actor->creature.facing)], 0,
                                   PLAYER_SPRITE_SLOT);
    }
    play_sound_if_enabled(AUDIO_JUMP);
    body->action_timer = 0;
    body->action_work.player.input_flags &= ~PLAYER_ON_GROUND;
}
