#include "shared/dungeon_actor_callbacks.h"
#include "dungeon/player/input.h"
#include "common.h"
#include "shared/dungeon_status.h"
#include "dungeon/player.h"
#include "dungeon/player/object.h"
#include "shared/actor_status_flags.h"

/* Gives control back to the player: at the end of the frames, or at once when off screen or carrying something. The
 * turn has no active actor any more unless a level-up is due. */
void finish_player_action_animation(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                                    ActorRecord *actor) {
    PlayerActionHandler handler;
    if (!(actor->creature.state_flags & ACTOR_CARRYING)) {
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            handler = handle_player_input;
        } else {
            return;
        }
    } else {
        handler = handle_carrying_player_input;
    }

    body->action_callback.player_handler = handler;
    if (can_entity_gain_level(actor) == 0) {
        g_dungeon_status.active_actor = NULL;
    }
}
