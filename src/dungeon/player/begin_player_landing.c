#include "shared/actor_status_flags.h"
#include "common.h"
#include "shared/game_work.h"
#include "shared/entity.h"
#include "dungeon/player.h"
#include "engine/graphics.h"
#include "dungeon/data.h"
#include "dungeon/player/action_handlers_data.h"

/* Start the player's landing, with the carrying or normal frames, unless gravity or landing is turned off. */
void begin_player_landing(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                          ActorRecord *actor) {
    if (!(body->action_state_flags & (ACTION_NO_GRAVITY | ACTION_NO_LANDING))) {
        body->action_id = PLAYER_STATE_LANDING;
        body->action_phase = PLAYER_LANDING_TOUCH_DOWN;
        body->action_callback.handler = NULL;
        body->action_work.player.input_flags &= ~PLAYER_LANDING_DUE;
        if (actor->creature.state_flags & ACTOR_CARRYING) {
            if (sprite->frameTable != player_alternate_motion_frames) {
                sprite->frameTable = player_alternate_motion_frames;
                set_sprite_animation_frame(sprite,
                                           player_alternate_motion_frames[VIEW_DIRECTION(actor->creature.facing)], 0,
                                           PLAYER_SPRITE_SLOT);
            }
        } else if (sprite->frameTable != player_tile_motion_frames) {
            sprite->frameTable = player_tile_motion_frames;
            set_sprite_animation_frame(sprite, player_tile_motion_frames[VIEW_DIRECTION(actor->creature.facing)], 0,
                                       PLAYER_SPRITE_SLOT);
        }
    }
}
