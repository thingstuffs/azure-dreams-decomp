#include "common.h"
#include "shared/entity.h"
#include "shared/game_state.h"
#include "engine/entity.h"
#include "engine/scene.h"
#include "slus.h"

/* Copy the snapshot's 0x13 actor words and its status word back into the actor, then reapply its effects. */
void restore_actor_stats_from_snapshot(ActorRecord *actor, TownSlotSnapshot *src)
{
    copy_words_forward((int *)actor, (int *)src, 0x13);
    actor->status_flags = src->f50;
    apply_entity_effects(actor);
}
