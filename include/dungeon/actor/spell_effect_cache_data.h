#ifndef DUNGEON_ACTOR_SPELL_EFFECT_CACHE_DATA_H
#define DUNGEON_ACTOR_SPELL_EFFECT_CACHE_DATA_H

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/effect/spell_effect.h"

/* The spell whose effect code was last requested from disc: its number in the low six bits, bit six for the alternate
 * table; negative when none is valid. */
extern s8 spell_effect_selector_cache;

/* The update routine of a spell effect, as run_active_node_callbacks calls it. Every spell body starts with SpellEffectHeader. */
typedef void (*SpellEffectUpdate)(SpellEffectHeader *effect, struct ObjectPosition *position, SpriteFrameState *sprite);

/* A spell effect program as read from disc: its first word is the address of its update routine. */
typedef struct SpellEffectModule {
    SpellEffectUpdate update;
} SpellEffectModule;

/* The program of the spell that was read last. */
#define SPELL_EFFECT_MODULE ((SpellEffectModule *)0x80024000)

/* Negative spell_effect_selector_cache values distinguish invalid code from a loaded runtime resource. */
enum SpellCacheState {
    /* Allow a dungeon resource directory lookup after loading a runtime resource */
    SPELL_CACHE_RUNTIME_RESOURCE = -2,
    SPELL_CACHE_INVALID = -1, /* Discard the cached spell selector so the next spell can load its code */
};

#endif
