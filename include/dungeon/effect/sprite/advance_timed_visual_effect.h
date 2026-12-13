#ifndef DUNGEON_OVL_191EEF8_H
#define DUNGEON_OVL_191EEF8_H
struct ObjectPosition;
#include "common.h"
#include "dungeon/effect/particle.h"
#include "m2c_compat.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "engine/node.h"
#include "sdk/libgpu.h"
#ifndef NULL
#define NULL 0
#endif

typedef struct {
    u8 pad_00[0x20];
    SpritePartTexture texture;
    ActorRecord *actor;
    ActorRecord *target;
    SpellEffectHeader *spell;
} MirroredSpriteBody;

/* Creates an owner-linked object with the supplied position and appearance. */
void draw_transformed_sprite_with_clip_rect(void *sprite, void *clip_rect, void *screen_pos, s32 clear_bg, s16 draw_flags);

extern RECT tiled_fade_initial_tile_rect;
extern SpritePartTexture mirrored_sprite_commands_template;
void expire_effect_at_unit_scale(ParticleCleanupEffectBody *state_data, struct ObjectPosition *unused, SpriteFrameState *scale_data);
void finish_timed_visual_effect(MirroredSpriteBody *body);
#include "dungeon/effect/particle/particle_update_flag.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/effect/sprite.h"
#endif
