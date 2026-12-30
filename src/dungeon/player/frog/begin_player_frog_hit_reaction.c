#include "dungeon/player/actor_sprite_sources.h"
#include "common.h"
#include "slus.h"
#include "dungeon/system/random.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "dungeon/actor.h"
#include "dungeon/player/action_handlers_data.h"
#include "shared/actor_status_flags.h"

/* Start the frog player's hit animation for the current facing. One time in four, clear the confusion, sleep and
 * paralysis flags. */
void begin_player_frog_hit_reaction(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                                    ActorRecord *actor) {
        /* The table is held in a local to match the original. */
    SpriteSourceEntry **table;
    body->action_id = PLAYER_STATE_FROG_HIT;
    body->action_phase = 0;
    body->action_callback.handler = NULL;
    if (!(generate_random_value() & 3)) {
        actor->creature.state_flags &= ~(ACTOR_CONFUSED | ACTOR_ASLEEP | ACTOR_PARALYZED);
    }
    table = player_frog_jump_direction_frames;
    sprite->frameTable = table;
    select_record_entry_and_value(sprite,
                                  table[VIEW_DIRECTION(actor->creature.facing)], 0);
}
