#include "shared/sprite_frame_state.h"
#include "common.h"
#include "dungeon/monster/ghosh.h"

#include "shared/entity.h"
#include "shared/actor_action_flags.h"

/* Restores Selfi's action handler and clears the flag owner's pending action flag. */
void install_selfi_action_handler(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *unused_sprite,
                                  ActorRecord *flag_owner) {
    body->action_callback.handler = &update_selfi_turn;
    flag_owner->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
}
