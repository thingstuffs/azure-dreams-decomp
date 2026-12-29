#include "dungeon/player/actor_sprite_sources.h"
#include "common.h"
#include "slus.h"
#include "dungeon/system/random.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "dungeon/actor.h"
#include "dungeon/player/action_handlers_data.h"
#include "shared/actor_status_flags.h"

struct Dst;
struct Elem;

/* Starts the hit state of the player turned into a frog, facing as the actor does; one time in four also ends
 * confusion, sleep and paralysis. */
void begin_player_frog_hit_reaction(ActorRecord *object, ObjectPosition *unused_position, SpriteFrameState *animation, ActorRecord *actor) {
        /* The table is held in a local to match the original. */
    SpriteSourceEntry **table;
    object->action_id = PLAYER_STATE_FROG_HIT;
    object->action_phase = 0;
    object->action_callback.handler = 0;
    if (!(generate_random_value() & 3)) {
        actor->creature.state_flags &= ~(ACTOR_CONFUSED | ACTOR_ASLEEP | ACTOR_PARALYZED);
    }
    table = player_frog_jump_direction_frames;
    animation->frameTable = table;
    select_record_entry_and_value(animation,
        table[VIEW_DIRECTION(actor->creature.facing)], 0);
}
