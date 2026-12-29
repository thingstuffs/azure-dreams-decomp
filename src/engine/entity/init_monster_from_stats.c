#include "common.h"
#include "engine/entity.h"
#include "slus/data.h"
#include "shared/entity.h"
#include "sdk/memory.h"

/* monster_native_trait_masks: word array indexed by monster id (used to seed obj+0x54). */

/* apply_entity_effects: post-init fixup on the struct just filled in (still
 * nonmatching elsewhere; only the arg setup here needs to match). */

/* Initialize a monster object from its initial-stats record and run the post-init fixup. */
/* Detail: copies the first 20 bytes of the initial stats, ORs in the record's flags, sets species, HP, MP, attack,
 * defense and native talents, then applies effects. */
void init_monster_from_stats(ActorRecord *actor, s16 monsterId)
{
    EntityInitialStats *stats = &initialStatsTable[monsterId];
    s32 *trait_mask = &monster_native_trait_masks[monsterId];
    u32 oldFlags, recFlags;

    memcpy(actor, stats, 20);

    oldFlags = actor->creature.property_flags;
    recFlags = stats->flags;
    actor->creature.species = monsterId;
    actor->creature.property_flags = oldFlags | recFlags;

    actor->creature.hp = stats->hp;
    actor->creature.mp = stats->mp;
    actor->creature.mp_fraction = 0xFF;
    actor->creature.current_attack = stats->attack;
    actor->creature.current_defense = stats->defense;
    actor->creature.approach_direction = 6;
    actor->creature.pending_experience_low = 0;
    actor->creature.pending_experience_high = 0;
    actor->creature.talent_flags = *trait_mask;
    apply_entity_effects(&actor->creature);
}
