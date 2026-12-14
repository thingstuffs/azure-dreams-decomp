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

typedef struct { s32 w0, w1, w2, w3; } Blk16;

typedef struct { s32 w0, w1; } Blk8;


typedef struct S_func_81904990_6 {
    u16 unk_00;
    u16 unk_02;
} S_func_81904990_6;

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
    u8 bytes[32];
} Copy32;

extern const u16 strip_texture_rect[4];
extern const u16 strip_small_texture_rect[4];
extern const SignedPair16 strip_direction_steps[8];
void *get_unused_text_buffer(void);
#include "dungeon/item.h"
#include "dungeon/effect/screen.h"
#include "shared/entity.h"
#include "sdk/libgpu.h"
#include "sdk/rand.h"
extern s32 generate_random_value(void);
extern u8 counter_halved_message[];
extern u8 counter_halve_failed_message[];
extern struct MATRIX *CompMatrix(void *, void *, void *);
extern void PushMatrix(s32, s32);
extern struct MATRIX *ScaleMatrix(void *, void *);
extern void SetRotMatrix(void *);
extern void SetTransMatrix(void *);
extern void RotTransPers4(void *, void *, void *, void *, void *, void *, void *, void *, void *, void *);
extern void RotMatrix(void *, void *);
extern s32 RotTransPers(void *, void *, void *, void *);
extern s16 traveling_strip_effect_updated[5];
extern s32 rsin(s32);
extern void draw_transformed_sprite_with_clip_rect(void *sprite, void *clip_rect, void *screen_pos, s32 clear_bg, s16 draw_flags);
extern u8 D_80026820[];
extern SpritePartTexture traveling_strip_control_command;
extern SpritePartTexture traveling_strip_mask_command;
extern SpritePartTexture traveling_strip_pulse_command;
extern SpritePartTexture traveling_strip_animation_slot_commands[2];
extern SpritePartTexture traveling_strip_main_command;
void try_halve_actor_counter(ActorRecord *entity, s32 chance, ActorRecord *caster);
void build_textured_sprite_strips(void *screen_pos, struct TravelingSpriteEffectBody *sprite, u32 *ordering_table, s32 draw_mode);
void draw_clipped_sprite_strips(TravelingSpriteEffectBody *draw_data, ScreenRect *clip_rect, StripScreenPoint *screen_pos, u16 clear_rect, s16 draw_param);
s32 draw_linked_brightness_points(PointRecord *first_point, ObjectPosition *first_position);
void raise_effect_to_height_limit(PointRecord *object, ObjectPosition *source);
void spawn_jittered_rising_tile_effect(ObjectNodeHeader *parent, s16 field_34, s32 field_28, s16 field_52, s16 offset_x, s16 offset_y, s16 offset_z);
void update_effect_animation_slots(TravelingSpriteEffectBody *anim_state);
void tick_strip_effect_countdown(StripCountdownBody *record);
void update_inverted_mask_strip_effect(TravelingSpriteEffectBody *context, ObjectPosition *unused, SpriteFrameState *effect_data);
void update_traveling_strip_effect(TravelingSpellBody *effect, ObjectPosition *motion, SpriteFrameState *render);
void update_effect_brightness_pulse(TravelingSpriteEffectBody *effect, ObjectPosition *unused, SpriteFrameState *target);
#endif
