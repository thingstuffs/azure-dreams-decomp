#ifndef DUNGEON_OVL_1972800_H
#define DUNGEON_OVL_1972800_H
struct SpriteFrameState;
#include "modules/dungeon_native_abi.h"
#include "shared/tile_object.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "dungeon/effect/spell_effect.h"
#include "shared/record_ptrs.h"
#include "shared/dir_step.h"
#include "dungeon/effect/motion.h"
/* Spell state for model launch, target color, and completion timing. */
typedef struct TimedModelTintSpellBody {
    SpellEffectHeader spell;
    u8 pad_0C[0x8];
    u16 unk_14;
    u16 timer;
    s16 countdown;
} TimedModelTintSpellBody;

void update_spiral_darkening_spell(TimedModelTintSpellBody *, struct ObjectPosition *);
void update_spiraling_effect_growth_and_fade(SpiralingBody *, ObjectPosition *, struct SpriteFrameState *);
void spawn_spiral_effect(ObjectNodeHeader *anchor, s16 angle, s16 unused, ActorRecord *target, s32 mirrored);
void create_spiral_spawner(ObjectNodeHeader *, s16, s16, ActorRecord *);
#include "dungeon/effect/screen.h"
#include "sdk/libgte.h"
#include "shared/sprite_part_command.h"
#include "dungeon/effect/mesh/linked_mesh_processor.h"
extern u8 directional_actor_effect_ellipse_parameters[];
extern SpritePartCommand directional_effect_sprite_data[];
extern s16 spiral_effect_stop_flag;
extern u16 spiral_effect_active_count[5];
#endif
