#ifndef DUNGEON_OVL_7F43F800_P08_H
#define DUNGEON_OVL_7F43F800_P08_H
#include "common.h"
#include "dungeon/monster/noise/behavior.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/entity.h"

#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "dungeon/actor/status.h"
#include "engine/node.h"
#include "engine/node/allocation.h"
#include "dungeon/player/object.h"
#include "dungeon/spell/casting_and_effect_loading.h"
#include "dungeon/system.h"
#include "engine/graphics.h"
#include "sdk/libgte.h"
#include "dungeon/effect/depth_projection_work.h"

/* Lifetime, direction, and anchor fields for the timed Noise visual node. */
typedef struct TimedActorVisualEffectBody {
    /* PAD: The 160 padding bytes preserve body offsets. Source and traces show no use after the node clear. */
    u8 pad_00[0x94];
    s16 direction;
    s16 ticks_remaining;
    u8 pad_98[0x6];
    s16 secondary_ticks;
    u8 pad_A0[0x2];
    s16 use_linked_position;
    u8 pad_A4[0x4];
    ObjectPosition *reference_position;
} TimedActorVisualEffectBody;

/* TimedActorVisualEffectBody.use_linked_position selects the flute effect anchor. */
enum NoiseAnchor {
    NOISE_ANCHOR_CASTER = 0, /* Use the caster position and compute depth bias relative to the caster */
    NOISE_ANCHOR_TARGET = 1, /* Use the target position and a fixed depth bias when a target exists */
};

#include "modules/dungeon_engine_tile_map_fragment_b5d50.h"

u32 try_apply_magic_bind_scaled(ActorRecord *source, ActorRecord *target);
#include "dungeon/effect/sprite/directional_depth_bias.h"
#include "dungeon/monster/noise_frames.h"
extern u8 noise_flute_effect_frames[];
void begin_noise_play_flute(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_noise_play_flute(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_effect_visuals_and_lifetime(TimedActorVisualEffectBody *body, ObjectPosition *position,
                                        SpriteFrameState *sprite);
#endif
