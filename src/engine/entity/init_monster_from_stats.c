#include "common.h"
#include "engine/entity.h"
#include "slus/data.h"
#include "shared/entity.h"

/* monster_native_trait_masks: word array indexed by monster id (used to seed obj+0x54). */

/* apply_entity_effects: post-init fixup on the struct just filled in (still
 * nonmatching elsewhere; only the arg setup here needs to match). */

/* Initialize a monster object from its initial-stats record and run the post-init fixup. */
/* Detail: copies the first 0x14 bytes of the record, ORs the record's flag word into the
 * object's existing flags, tags the object with its monster id, seeds a few fixed/derived
 * byte fields and the per-id word from monster_native_trait_masks at obj+0x54, then runs apply_entity_effects. */
void init_monster_from_stats(ActorRecord *obj, s16 monsterId)
{
    EntityInitialStats *rec = &initialStatsTable[monsterId];
    s32 *d6d8 = &monster_native_trait_masks[monsterId];
    u32 oldFlags, recFlags;

    __builtin_memcpy(obj, rec, 16);
    ((u32 *)obj)[4] = ((u32 *)rec)[4];

    oldFlags = obj->flags14;
    recFlags = rec->flags;
    obj->species = (u8)monsterId;
    obj->flags14 = oldFlags | recFlags;

    obj->hp = rec->hp;
    obj->mp = rec->mp;
    obj->mp_fraction = 0xFF;
    obj->current_attack = rec->attack;
    obj->current_defense = rec->defense;
    obj->approach_direction = 6;
    obj->pending_experience_low = 0;
    obj->pending_experience_high = 0;
    obj->status_flags = *d6d8;
    apply_entity_effects(obj);
}
