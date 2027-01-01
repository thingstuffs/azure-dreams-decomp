#ifndef DUNGEON_SPELL_BURNING_BLADE_H
#define DUNGEON_SPELL_BURNING_BLADE_H
struct SpriteFrameState;
#include "dungeon/effect/sprite/unaligned_direction_steps.h"
#include "shared/tile_object.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "dungeon/effect/spell_effect.h"
#include "shared/record_ptrs.h"
#include "shared/dir_step.h"
#include "dungeon/effect/motion.h"

void update_burning_blade_spell(TargetTintWork *, struct ObjectPosition *);
void update_spiraling_effect_growth_and_fade(SpiralingBody *, ObjectPosition *, struct SpriteFrameState *);
void spawn_spiral_effect(ObjectNodeHeader *anchor, s16 angle, s16 unused, ActorRecord *target, s32 mirrored);
void create_spiral_spawner(ObjectNodeHeader *, s16, s16, ActorRecord *);
#include "dungeon/effect/screen.h"
#include "sdk/libgte.h"
#include "shared/sprite_part_command.h"
extern struct DungeonParameters directional_actor_effect_ellipse_parameters;
extern SpritePartCommand directional_effect_sprite_data[];
extern s16 spiral_effect_stop_flag;
extern u16 spiral_part_updates[5];
#endif
