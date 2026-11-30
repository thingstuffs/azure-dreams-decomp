#ifndef DUNGEON_OVL_1924800_H
#define DUNGEON_OVL_1924800_H
#include "dungeon/effect/mesh.h"
#include "shared/dungeon_effect_views.h"
#include "common.h"
#include "slus/data.h"
#include "m2c_compat.h"
#include "modules/dungeon_native_abi.h"
#include "shared/dir_step.h"
#include "shared/dungeon_status.h"
#include "shared/entity_height_offsets.h"
#include "shared/game_work.h"
#include "shared/gpu_packets.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/vector.h"
#include "dungeon/effect.h"
#include "dungeon/effect/spell_effect.h"
#include "sdk/libgte_matrix.h"

typedef u8 *(*FnPtr)(void *, s32, void *, void *, u8 *);

typedef struct { s32 w0, w1, w2, w3; } Blk16;

typedef struct { s32 w0, w1; } Blk8;

typedef struct { s32 a0,a1,a2,a3,a4,a5,a6,a7,a8,a9; } Blk40;

typedef struct S_func_81904990_3 {
    u8 unk_00;
    u8 unk_01;
    u8 unk_02;
    u8 unk_03;
    u16 unk_04;
    u16 unk_06;
    union {
        FnPtr as_FnPtr_08;
        u8 as_u8_08;
        struct {
            u8 pad_08[0x1];
            u8 unk_09;
        } as_u8_09;
        struct {
            u8 pad_08[0x2];
            u8 unk_0A;
        } as_u8_0A;
        struct {
            u8 pad_08[0x3];
            u8 unk_0B;
        } as_u8_0B;
    } unk_08;
} S_func_81904990_3;

typedef struct S_func_81904990_6 {
    u16 unk_00;
    u16 unk_02;
} S_func_81904990_6;

typedef struct S_func_81904990_7 {
    union {
        s32 as_s32_00;
        struct {
            u8 pad_00[0x3];
            s8 unk_03;
        } as_s8_03;
    } unk_00;
    s32 unk_04;
    s16 unk_08;
    s16 unk_0A;
    union {
        s16 as_s16_0C;
        struct {
            u8 pad_0C[0x1];
            u8 unk_0D;
        } as_u8_0D;
    } unk_0C;
    u16 unk_0E;
    u16 unk_10;
    s16 unk_12;
    union {
        s16 as_s16_14;
        u8 as_u8_14;
        struct {
            u8 pad_14[0x1];
            u8 unk_15;
        } as_u8_15;
    } unk_14;
    u16 unk_16;
    u16 unk_18;
    s16 unk_1A;
    union {
        s16 as_s16_1C;
        struct {
            u8 pad_1C[0x1];
            u8 unk_1D;
        } as_u8_1D;
    } unk_1C;
    u8 pad_1E[0x2];
    s16 unk_20;
    s16 unk_22;
    union {
        s16 as_s16_24;
        u8 as_u8_24;
        struct {
            u8 pad_24[0x1];
            u8 unk_25;
        } as_u8_25;
    } unk_24;
} S_func_81904990_7;

typedef struct ScreenRect {
    u16 x;
    s16 y;
    s32 size;
} ScreenRect;

typedef struct {
    u8 bytes[0x20];
} LocalPoints;

typedef struct {
    u16 x;
    u16 y;
    u16 w;
    u16 h;
} Box __attribute__((packed));

typedef struct {
    u16 x;
    u16 y;
    u16 z;
    u16 pad;
} PackedVector __attribute__((packed));

typedef struct {
    u8 bytes[12];
} Copy12;

typedef struct {
    u8 bytes[32];
} Copy32;

extern const u16 strip_texture_rect[4];
extern const u16 strip_small_texture_rect[4];
extern const s16 strip_direction_steps[8][2];
void *get_unused_text_buffer(void);
#include "dungeon/item.h"
#include "dungeon/effect/screen.h"
#include "shared/entity.h"
#include "sdk/libgpu.h"
#include "sdk/rand.h"
extern s32 generate_random_value(void);
extern u8 counter_halved_message[];
extern u8 counter_halve_failed_message[];
extern void CompMatrix(void *, void *, void *);
extern void PushMatrix(s32, s32);
extern void PopMatrix(s32);
extern void ScaleMatrix(void *, void *);
extern void SetRotMatrix(void *);
extern void SetTransMatrix(void *);
extern void RotTransPers4(void *, void *, void *, void *, void *, void *, void *, void *, void *, void *);
extern void RotMatrix(void *, void *);
extern u32 RotTransPers(void *, void *, void *, void *);
extern s16 traveling_strip_effect_updated[5];
extern s32 rsin(s32);
extern void draw_transformed_sprite_with_clip_rect(void *, void *, void *, s32, s32);
extern u8 D_80026820[];
extern u8 D_80026760[12];
extern u8 D_8002676C[12];
extern u8 D_80026778[12];
extern u8 D_80026784[24];
extern u8 D_800267A8[12];
void try_halve_actor_counter(u8 *entity, s32 chance, void *unused_context);
void build_textured_sprite_strips(void *screen_pos, struct TravelingSpriteEffectBody *sprite, u32 *ordering_table, s32 draw_mode);
void draw_clipped_sprite_strips(TravelingSpriteEffectBody *draw_data, ScreenRect *clip_rect, StripScreenPoint *screen_pos, u16 clear_rect, s16 draw_param);
s32 draw_linked_brightness_points(PointRecord *first_point, ObjectPosition *first_position);
void raise_effect_to_height_limit(PointRecord *object, ObjectPosition *source);
void spawn_jittered_rising_tile_effect(ObjectNodeHeader *parent, s16 field_34, s32 field_28, s16 field_52, s16 offset_x, s16 offset_y, s16 offset_z);
void update_effect_animation_slots(TravelingSpriteEffectBody *anim_state);
void tick_strip_effect_countdown(StripCountdownBody *record);
void update_inverted_mask_strip_effect(TravelingSpriteEffectBody *context, void *unused, SpriteFrameState *effect_data);
void update_traveling_strip_effect(TravelingSpellBody *effect, ObjectPosition *motion, SpriteFrameState *render);
void update_effect_brightness_pulse(TravelingSpriteEffectBody *effect, void *unused, SpriteFrameState *target);
#endif
