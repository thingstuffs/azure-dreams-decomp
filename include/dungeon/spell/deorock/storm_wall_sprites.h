#ifndef DUNGEON_SPELL_DEOROCK_STORM_WALL_SPRITES_H
#define DUNGEON_SPELL_DEOROCK_STORM_WALL_SPRITES_H
#include "shared/sprite_part_command.h"

struct SpriteFrameState;
#include "dungeon/effect/spell_effect.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/sprite_source.h"
#include "sdk/rand.h"

/* TransformSpellState: the body installed by create_actor_spell_effect for resource 24. ObjectNodeHeader precedes
 * it; position and sprite remain separate records. */
typedef s16 TransformHalf;

typedef struct TransformSpellState {
    SpellEffectHeader spell;
    u16 pad_0c;
    TransformHalf direction;
    TransformHalf ticks;
    TransformHalf duration;
    s16 active;
    s16 tile_x;
    s16 tile_y;
    s16 height;
    u8 kind;
    u8 pad_1d[3];
    ObjectNodeHeader *visual;
} TransformSpellState;

/* Three arcing sprites copy the spell motion and report each update to their owner. */
typedef struct TransformArcSpriteBody {
    s16 elapsed;
    s16 duration;
    s32 base_z;
    TransformSpellState *owner;
} TransformArcSpriteBody;

/* Body of the sprite create_growing_wall_sprite makes: the stage of its brightening growth, the updates
 * counted in that stage and the stage length, and the owner whose update count it advances. */
typedef struct TransformGrowthSpriteBody {
    s16 stage;
    s16 stage_ticks;
    s16 stage_length;
    u8 pad_06[0x2];
    TransformSpellState *owner;
} TransformGrowthSpriteBody;

extern SpritePartCommand wall_of_storm_arc_sprite_source[];
s32 transform_effect_tag(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
extern SpriteSourceEntry wall_of_storm_sprite_sources[];
ObjectNodeHeader *create_wall_of_storm_arc_sprite(TransformSpellState *owner, ObjectPosition *origin, s16 duration);
void update_brightening_growth_effect(TransformGrowthSpriteBody *growth, ObjectPosition *unused_position,
                                      struct SpriteFrameState *sprite);
ObjectNodeHeader *create_growing_wall_sprite(TransformSpellState *owner, ObjectPosition *transform);
void update_deorock_spell(TransformSpellState *spell, ObjectPosition *position, struct SpriteFrameState *sprite);
#endif
