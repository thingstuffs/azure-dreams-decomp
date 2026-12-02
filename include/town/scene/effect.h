#ifndef TOWN_SCENE_EFFECT_H
#define TOWN_SCENE_EFFECT_H

#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "shared/movie_list.h"


struct RisingScoreChild;

/* advance_effect_and_reduce_scale.c */
void advance_effect_and_reduce_scale(struct RisingScoreChild *effect, ObjectPosition *motion, SpriteFrameState *scale);

typedef struct EffectState {
    u8 pad_00[0x66];
    union { s16 s; u16 u; } angle;
    u8 pad_68[0x2F];
    s8 style;
    s32 context;
    struct EffectState *parent;
} EffectState;

typedef union EffectRender {
    SpriteFrameState state;
    struct {
        u8 pad_00[8];
        union { void *pointer; s32 id; } source;
    } source;
} EffectRender;

typedef struct EffectNode {
    u8 pad_00[8];
    ObjectPosition *position;
    EffectRender *render;
    void *callback;
    u8 pad_14[12];
} EffectNode;

typedef union EffectPointer {
    EffectState *state;
    EffectNode *node;
    ObjectPosition *position;
} EffectPointer;

void create_map_particle_effect(EffectState *parent, ObjectPosition *position, SpriteFrameState *unused_sprite);

/* Callback entry points. */
struct RisingScoreFade;
void fade_effect_color_until_done(struct RisingScoreFade *effect);

/* Owner declarations appended by tools/headers (append-only; the lines above are hand-kept). */
struct ObjectPosition;
void spawn_offset_seed_effect(struct ObjectPosition *seed);
void spawn_scattered_seed_effect(struct ObjectPosition *seed);

extern u8 shop_display_counter_text_template[];
extern u8 D_805267AC[];
extern u8 D_805301F0[];

extern u8 offset_seed_effect_frames[];
extern s32 D_802843EC[];
extern u8 D_8052EA14[];
extern u8 D_8052EDB8[];
extern u8 D_8052FA64[];
extern u8 D_8052FD0C[];
extern u8 D_8052FD60[];

extern MovieListNode D_800D42CC;

#endif
