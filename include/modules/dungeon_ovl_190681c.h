#ifndef DUNGEON_OVL_190681C_H
#define DUNGEON_OVL_190681C_H
#include "dungeon/effect/sprite/fading_entries.h"
#include "common.h"
#include "dungeon/effect/particle.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "shared/game_work.h"
#include "sdk/libc.h"
#include "dungeon/level.h"
#include "sdk/abs.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"

/* Advance the effect through target selection, movement, impact, and cleanup. */


/* Queues a textured quad at the supplied world position. */
ObjectNodeHeader *allocate_list_node(s32, void *);
#include "engine/node/registration.h"
s32 resolve_record_orientation_or_fallback(void *, void *, void *, s32);
s32 get_spell_range(s16 entry_index);
void unlink_node(void *);
#include "dungeon/effect/sprite/offset_parent.h"
void D_800249DC(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
#endif
