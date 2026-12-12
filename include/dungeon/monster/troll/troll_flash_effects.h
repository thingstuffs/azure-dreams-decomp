#ifndef DUNGEON_OVL_7F469800_P01_H
#define DUNGEON_OVL_7F469800_P01_H
#include "engine/node/registration.h"
#include "sdk/libc.h"
#include "sdk/libgte.h"
#include "shared/sprite_part_command.h"
#include "dungeon/actor.h"
#include "dungeon/actor/animation.h"
#include "engine/node/allocation.h"
#include "dungeon/actor/status.h"

struct SpriteFrameState;
#include "common.h"
#include "dungeon/entity_spawn_variant_data.h"
#include "dungeon/monster/u_boat.h"
#include "shared/object_flags.h"

typedef struct ActorActionEffectBody {
    u8 pad_00[0x94];
    s16 facing;
    s16 remaining_count;
    u8 pad_98[0x6];
    s16 divisor;
} ActorActionEffectBody;




/* Body of the color burst particle: spawn_random_color_burst_particle fills it and installs
 * update_saved_rgb_fade, which fades the sprite from the start color over the remaining ticks. */
typedef struct ColorBurstFadeBody {
    u8 red;
    u8 green;
    u8 blue;
    u8 pad_03[0x15];
    u16 remaining;
    s16 divisor;
    u8 pad_1C[0x3C];
    s16 unk_58;
    s16 unk_5A;
    s16 unk_5C;
    s16 unk_5E;
    s16 unk_60;
    s16 unk_62;
} ColorBurstFadeBody;


#include "records/Rec_D_80082E80.h"

typedef struct T_80170F94_S_80170F94_1 {
    u8 pad_00[0xE];
    s16 unk_0E;
    u8 pad_10[0x8];
    s16 unk_18;
    u16 unk_1A;
    u8 pad_1C[0x24];
    s32 unk_40;
    s32 unk_44;
    s32 unk_48;
    s32 unk_4C;
    s32 unk_50;
    s32 unk_54;
} T_80170F94_S_80170F94_1;

#include "shared/object_node.h"
#include "shared/entity_height_offsets.h"
#include "records/Rec_func_8017121C_arg1.h"
#include "shared/entity.h"

#ifndef NULL
#define NULL 0
void update_troll_behavior(ActorRecord *actor, ObjectPosition *context, SpriteFrameState *sprite, ActorRecord *state);

#endif

/* Body of the targeted flash: create_targeted_motion_effect fills it and installs update_stepped_rgb_flash,
 * which steps the sprite color down from these bytes until the remaining count runs out. */
typedef struct TargetedFlashEffectBody {
    u8 red;
    u8 green;
    u8 blue;
    u8 pad_03[0x15];
    s16 remaining;
    s16 unk_1A;
    u8 pad_1C[0x3C];
    s16 unk_58;
    s16 unk_5A;
    s16 unk_5C;
    s16 unk_5E;
    s16 unk_60;
    s16 unk_62;
} TargetedFlashEffectBody;




#include "shared/slus_callbacks.h"
#include "shared/game_work.h"

typedef struct { s32 w0, w1, w2, w3; } Blk16;




typedef struct GrowingRotatingFlashBody {
    u8 pad_00[0x18];
    u16 lifetime;
    u16 duration;
    u8 pad_1C[8];
    SpritePartTexture source_copy;
} GrowingRotatingFlashBody;

/* Owner body stored in the tracked attachment node at body offset 0x20. */
typedef struct TrackedAttachmentSpriteBody {
    u8 pad_00[0x20];
    ActorRecord *owner_body;
    SpritePartTexture source_copy;
} TrackedAttachmentSpriteBody;

#include "shared/sprite_frame_state.h"



extern s16 sample_terrain_surface_height(u16 x, u16 y, s16 min_height);
#include "engine/scene.h"
extern s32 generate_random_value(void);
typedef struct TrollFacingOffset {
    s16 x;
    s16 y;
} TrollFacingOffset;
extern TrollFacingOffset troll_facing_effect_xy_offsets[8];
extern u8 troll_ranged_effect_direction_frames[];
extern SpritePartTexture troll_rotating_flash_sprite_source;
#include "dungeon/monster/troll_frames.h"


extern SpritePartTexture troll_tracked_attachment_sprite_source;
extern u8 D_801720B4[];



void update_stepped_rgb_flash(TargetedFlashEffectBody *fade_state, ObjectPosition *unused, SpriteFrameState *sprite);
void update_normalized_gray_fade(ActorActionEffectBody *countdownState, ObjectPosition *unused, SpriteFrameState *output);
void update_saved_rgb_fade(ColorBurstFadeBody *fade, ObjectPosition *unused, SpriteFrameState *output);
void update_growing_rotating_flash(GrowingRotatingFlashBody *effect, ObjectPosition *unused, SpriteFrameState *visual);
void update_growing_bouncing_effect(T_80170F94_S_80170F94_1 *effect, ObjectPosition *position, struct SpriteFrameState *sprite);
#include "dungeon/monster/troll.h"
void update_tracked_attachment_sprite(TrackedAttachmentSpriteBody *object, ObjectPosition *position, SpriteFrameState *part_state);
void create_tracked_attachment_sprite(ActorRecord *attachment, ObjectPosition *base_position);
void * create_actor_entity(s16 spawn_flags, s32 sprite_x, s32 sprite_y, s32 initial_height);

#endif
