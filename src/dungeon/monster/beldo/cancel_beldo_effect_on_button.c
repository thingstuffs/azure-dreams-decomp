#include "common.h"
#include "shared/game_work.h"
#include "engine/object.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/monster/beldo.h"
#include "shared/pad_state.h"


/* Runs the global handler and clears both record flags when bit 21 is set. */
void queue_beldo_script_on_second_pad_circle(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *unused_sprite, ActorRecord *actor) {
    if (g_game_work.pressed_buttons & PAD_SECOND(PAD_CIRCLE)) {
        queue_pool_service_script(beldo_effect_pool_script);
        actor->creature.pending_turn_updates = 0;
        body->action_phase = 0;
    }
}
