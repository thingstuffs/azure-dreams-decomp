#include "common.h"
#include "engine/entity.h"
#include "slus/data.h"
#include "shared/entity.h"
#include "sdk/memory.h"

/* monster_native_trait_masks: word array indexed by monster id (used to seed obj+0x54). */

/* apply_entity_effects: post-init fixup on the struct just filled in (still
 * nonmatching elsewhere; only the arg setup here needs to match). */

/* Initialize a monster object from its initial-stats record and run the post-init fixup. */
/* Detail: copies the first 0x14 bytes of the record, ORs the record's flag word into the
 * object's existing flags, tags the object with its monster id, seeds a few fixed/derived
 * byte fields and the per-id word from monster_native_trait_masks at obj+0x54, then runs apply_entity_effects. */
void init_monster_from_stats(ActorRecord *actor, s16 monsterId)
{
    EntityInitialStats *rec = &initialStatsTable[monsterId];
    s32 *trait_mask = &monster_native_trait_masks[monsterId];
    u32 oldFlags, recFlags;

    memcpy(actor, rec, 20);

    oldFlags = actor->flags14;
    recFlags = rec->flags;
    actor->species = monsterId;
    actor->flags14 = oldFlags | recFlags;

    actor->hp = rec->hp;
    actor->mp = rec->mp;
    actor->mp_fraction = 0xFF;
    actor->current_attack = rec->attack;
    actor->current_defense = rec->defense;
    actor->approach_direction = 6;
    actor->pending_experience_low = 0;
    actor->pending_experience_high = 0;
    actor->status_flags = *trait_mask;
    apply_entity_effects(actor);
}
