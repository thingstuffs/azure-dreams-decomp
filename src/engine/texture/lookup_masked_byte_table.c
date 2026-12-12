#include "common.h"
#include "shared/entity.h"

#include "modules/dungeon_ovl_cb9000.h"

extern u8 texture_masked_byte_values[];

/* Select one of the eight bytes using the actor's low property bits. */
s32 lookup_masked_byte_table(ActorRecord *actor) {
    u8 lookup_table[8];

    __builtin_memcpy(lookup_table, texture_masked_byte_values, sizeof(lookup_table));
    return lookup_table[actor->flags14 & 7];
}
