#ifndef DUNGEON_ACTOR_SPELL_RESOURCE_IDS_G00331_H
#define DUNGEON_ACTOR_SPELL_RESOURCE_IDS_G00331_H
/* Spell resource ids shared declarations. */

#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/entity.h"

typedef struct Inner {
    u8 pad[1];
    u8 flag;
} Inner;

#include "dungeon/actor/spell_resource_ids_data.h"

/* Functions defined in this file. */
s16 resolve_spell_effect_resource_id(s16 index);

#endif
