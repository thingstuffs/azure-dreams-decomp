#include "dungeon/player/actor_sprite_sources.h"
#include "common.h"
#include "slus.h"
#include "dungeon/system/random.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "dungeon/actor.h"

struct Dst;
struct Elem;

/* Resets the actor action state, sometimes clears flags 0x620, and selects the alternate animation for
   its facing. */
void run_saved_actor_action(ActorRecord *object_arg, ObjectPosition *unused, SpriteFrameState *animation, ActorRecord *actor) {
        ActorRecord *object = object_arg;
        /* The table is held in a local to match the original. */
    void **table;
        /* animation and actor are copied to locals first, in this order, to match the original. */
    SpriteFrameState *saved2 = animation;
    ActorRecord *saved = actor;
    object->action_id = 0x39;
    object->action_phase = 0;
    object->unk_8C.handler = 0;
    if (!(generate_random_value() & 3)) {
        saved->flags1C = (saved->flags1C & ~0x620);
    }
    table = actor_alternate_frames;
    saved2->frameTable = table;
    select_record_entry_and_value(saved2,
        table[VIEW_DIRECTION(saved->facing)], 0);
}
