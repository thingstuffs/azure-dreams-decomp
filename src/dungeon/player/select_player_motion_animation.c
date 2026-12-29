#include "shared/actor_status_flags.h"
#include "common.h"
#include "shared/game_work.h"
#include "shared/entity.h"
#include "dungeon/player.h"
#include "engine/graphics.h"
#include "dungeon/data.h"
#include "dungeon/player/action_handlers_data.h"

/* Start the player's landing, with the carrying or normal frames, unless gravity or landing is turned off. */
void begin_player_landing(ActorRecord *entity, ObjectPosition *unused_position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (!(entity->action_state_flags & (ACTION_NO_GRAVITY | ACTION_NO_LANDING))) {
        entity->action_id = PLAYER_STATE_LANDING;
        entity->action_phase = 0;
        entity->action_callback.handler = 0;
        entity->action_work.player.input_flags &= ~PLAYER_LANDING_DUE;
        if (actor->creature.state_flags & ACTOR_CARRYING) {
            if (sprite->frameTable != player_alternate_motion_frames) {
                sprite->frameTable = player_alternate_motion_frames;
                set_sprite_animation_frame(sprite, player_alternate_motion_frames[VIEW_DIRECTION(actor->creature.facing)], 0, PLAYER_SPRITE_SLOT);
            }
        } else if (sprite->frameTable != player_tile_motion_frames) {
            sprite->frameTable = player_tile_motion_frames;
            set_sprite_animation_frame(sprite, player_tile_motion_frames[VIEW_DIRECTION(actor->creature.facing)], 0,
                                       PLAYER_SPRITE_SLOT);
        }
    }
}
