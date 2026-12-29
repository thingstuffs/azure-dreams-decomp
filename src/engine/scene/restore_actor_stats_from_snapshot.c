#include "common.h"
#include "shared/entity.h"
#include "shared/game_state.h"
#include "engine/entity.h"
#include "engine/scene.h"
#include "slus.h"

/* Restore the first 0x13 words and the talent flags from the snapshot, then reapply the creature's effects. */
void restore_actor_stats_from_snapshot(FamiliarRecord *creature, TownSlotSnapshot *src)
{
    copy_words_forward(creature, src, SLOT_SNAPSHOT_PREFIX_WORDS);
    creature->talent_flags = src->talent_flags;
    apply_entity_effects(creature);
}
