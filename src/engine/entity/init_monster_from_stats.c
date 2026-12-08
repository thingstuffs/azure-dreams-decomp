#include "common.h"
#include "engine/entity.h"
#include "slus/data.h"
#include "shared/entity.h"

/* monster_native_trait_masks: word array indexed by monster id (used to seed obj+0x54). */

/* apply_entity_effects: post-init fixup on the struct just filled in (still
 * nonmatching elsewhere; only the arg setup here needs to match). */

/* 16-byte block (4 words) used to copy the first 4 record fields into the
 * object in one shot, matching retail's load-x4/store-x4 grouping. */
typedef struct {
    u32 w0, w1, w2, w3;
} S_80042640_Block16;

/* Initialize a monster object from its initial-stats record and run the post-init fixup. */
/* Detail: copies the first 0x14 bytes of the record, ORs the record's flag word into the
 * object's existing flags, tags the object with its monster id, seeds a few fixed/derived
 * byte fields and the per-id word from monster_native_trait_masks at obj+0x54, then runs apply_entity_effects. */
void init_monster_from_stats(ActorRecord *obj, s16 monsterId)
{
    u8 *dst = (u8 *)obj;
    EntityInitialStats *rec = &initialStatsTable[monsterId];
    s32 *d6d8 = &monster_native_trait_masks[monsterId];
    u32 oldFlags, recFlags;

    *(S_80042640_Block16 *)(dst + 0x00) = *(S_80042640_Block16 *)rec;
    *(u32 *)(dst + 0x10) = ((u32 *)rec)[4];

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
