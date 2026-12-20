#ifndef TOWN_MENU_PAIRED_OFFSET_EFFECTS_G00579_H
#define TOWN_MENU_PAIRED_OFFSET_EFFECTS_G00579_H
/* inferred-strong paired_offset_effects_g00579; shared declarations. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_800A97E8. */

#include "common.h"
#include "shared/vector.h"
#include "town/person/effects.h"

struct ObjectPosition;
struct TownObjectRecord;
struct SpriteFrameState;



/* Pair of source offsets used for both spawned positions. */
typedef struct PairedEffectOffsets {
    u8 pad_00[0x4];
    s32 first_component;
    u8 pad_08[0x8];
    s32 second_component;
} PairedEffectOffsets;

/* The ramp passes its own body again for the offsets used by both spawns. */
typedef struct PairedEffectState {
    u8 pad_00[0xC];
    PairedEffectOffsets *offsets;
} PairedEffectState;

#include "town/menu/object/create_positioned_sprite_object_g01142.h"
#include "shared/entity.h"

extern PairedEffectOffsets paired_effect_spawn_offsets;

void create_paired_offset_effects(struct TownObjectRecord *owner, PairedEffectState *spawn_state, IntVector3 *origin, struct SpriteFrameState *color);

#endif
