#include "common.h"
#include "shared/entity.h"
#include "shared/game_state.h"
#include "engine/entity.h"
#include "engine/scene.h"
#include "slus.h"

/* Copy the snapshot's 0x13 actor words and its status word back into the creature, then reapply its effects. */
void restore_actor_stats_from_snapshot(FamiliarRecord *creature, TownSlotSnapshot *src)
{
    copy_words_forward(creature, src, 0x13);
    creature->talent_flags = src->talent_flags;
    apply_entity_effects(creature);
}
