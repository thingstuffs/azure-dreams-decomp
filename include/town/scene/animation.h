#ifndef TOWN_SCENE_ANIMATION_H
#define TOWN_SCENE_ANIMATION_H
struct TownCollectionSequence;

#include "common.h"
#include "shared/town_state.h"

struct FallingTimedSceneObject;

struct ObjectPosition;
struct SpriteFrameState;

/* Controller shared by the timed actor creator and its falling objects. */
typedef struct FallingSceneController {
    s16 state;
    s16 timer;
    u16 phase;
    s16 value;
    s16 level;
    s16 count;
    u16 flags;
} FallingSceneController;

struct RisingScorePanel;

/* Body of the rising effect object: root link, mode, and per-frame state. */
typedef struct RisingEffectObject {
    /* 0x00 */ struct RisingScorePanel *root;
    /* 0x04 */ s32 velocity_x;
    /* 0x08 */ s32 accel_x;
    /* 0x0C */ s16 mode;
    /* 0x0E */ s16 timer;
    /* 0x10 */ u16 flags;
} RisingEffectObject;

/* draw_rotating_collection_frame.c */
void draw_rotating_collection_frame(struct TownCollectionSequence *object);

/* Body passed to the collection-center update callback installed by create_collection_center_group. */
typedef struct CollectionCenterControlBody {
    /* 0x00 */ void *work;
    /* 0x04 */ s32 previous_x;
    /* 0x08 */ s32 previous_y;
    /* 0x0C */ u8 pad_0C[0x4C];
    /* 0x58 */ s32 unk_58;
    /* 0x5C */ s32 unk_5C;
    /* 0x60 */ u8 pad_60[0x2];
    /* 0x62 */ u16 unk_62;
    /* 0x64 */ u8 pad_64[0x8];
    /* 0x6C */ s32 unk_6C;
    /* 0x70 */ s16 phase;
    /* 0x72 */ u16 phase_value;
    /* 0x74 */ u16 stop_ticks;
} CollectionCenterControlBody;

/* Callback entry points. */
void animate_collection_center_sprite(CollectionCenterControlBody *ctrl, struct ObjectPosition *setup, struct SpriteFrameState *view);
void animate_falling_timed_object(struct FallingTimedSceneObject *obj, struct ObjectPosition *motion, struct SpriteFrameState *incoming_out);
void animate_rising_effect_object(RisingEffectObject *obj, struct ObjectPosition *state_in, struct SpriteFrameState *sprite);

/* Owner declarations appended by tools/headers (append-only; the lines above are hand-kept). */
/* Copied into the new score node before its bouncing callback is installed. */
typedef struct BouncingScoreBody {
    s16 state;
    s16 timer;
    struct BouncingScoreEntity *entity;
    u8 work[0x15];
    u8 scene_active;
    u8 pad1E[0x32];
    u8 *motion_data;
    s16 kind;
    s16 threshold;
} BouncingScoreBody;
void animate_bouncing_score_object(BouncingScoreBody *st, struct ObjectPosition *mot, struct SpriteFrameState *act);

extern u16 D_80132AEA[];
extern u8 timed_round_finish_label[16];
extern u8 falling_timed_object_hit_scale_x_table[];
extern u8 falling_timed_object_hit_scale_y_table[];
extern u8 D_805266D8[];
extern u8 D_8052BC80[16];
extern u8 D_8053013C[];

extern u8 rising_effect_split_negative_velocity_y_sprite_source[];
extern u8 rising_effect_split_positive_velocity_y_sprite_source[];
extern u8 falling_timed_object_frames[];
extern u8 falling_timed_object_horizontal_frames[];
extern u8 falling_timed_object_vertical_frames[];
extern u8 falling_timed_object_spawn_frames[16];
extern u8 D_805305D8[];
extern u8 D_80530638[];
extern u8 D_8053067C[];
extern u8 gym_survival_label[16];
extern u8 D_80528910[];
extern u8 D_8052BC34[16];
extern TownRewardValues bouncing_score_pickup_reward_units;
extern u8 D_80288F60[];
extern u8 D_80288F88[];
extern u8 D_80288FF0[];
extern u8 D_80289030[];
extern u8 D_80289058[];
extern s32 D_80526430[3];
#endif
