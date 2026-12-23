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

/* Resets the actor action state, sometimes clears flags 0x620, and selects the alternate animation for
   its facing. */
void run_saved_actor_action(ActorRecord *object, ObjectPosition *unused_position, SpriteFrameState *animation, ActorRecord *actor) {
        /* The table is held in a local to match the original. */
    void **table;
    object->action_id = PLAYER_STATE_FROG_HIT;
    object->action_phase = 0;
    object->action_callback.handler = 0;
    if (!(generate_random_value() & 3)) {
        actor->flags1C &= ~(ACTOR_CONFUSED | ACTOR_ASLEEP | ACTOR_PARALYZED);
    }
    table = actor_alternate_frames;
    animation->frameTable = table;
    select_record_entry_and_value(animation,
        table[VIEW_DIRECTION(actor->facing)], 0);
}
