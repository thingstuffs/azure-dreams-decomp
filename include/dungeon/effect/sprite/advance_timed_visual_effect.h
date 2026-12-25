#ifndef DUNGEON_OVL_191EEF8_H
#define DUNGEON_OVL_191EEF8_H
struct ObjectPosition;
#include "common.h"
#include "dungeon/effect/particle.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "engine/node.h"
#include "sdk/libgpu.h"

typedef struct {
    u8 pad_00[0x20];
    SpritePartTexture texture;
    ActorRecord *actor;
    ActorRecord *target;
    SpellEffectHeader *spell;
} MirroredSpriteBody;

/* Creates an owner-linked object with the supplied position and appearance. */

extern RECT tiled_fade_initial_tile_rect;
extern u32 tiled_fade_pixels[0x1F8]; /* one tile of 24 x 21 pixels fills half of it; words because LoadImage and StoreImage take words */
extern SpritePartTexture mirrored_sprite_commands_template;
void finish_timed_visual_effect(MirroredSpriteBody *body);
#include "dungeon/effect/particle/particle_update_flag.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/effect/sprite.h"
#endif
