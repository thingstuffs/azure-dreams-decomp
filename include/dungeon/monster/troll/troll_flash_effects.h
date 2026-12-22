#ifndef DUNGEON_OVL_7F469800_P01_H
#define DUNGEON_OVL_7F469800_P01_H
#include "dungeon/level/terrain_surface_height_api.h"
#include "engine/node/registration.h"
#include "shared/vector.h"
#include "dungeon/monster/action_effects.h"
#include "sdk/libc.h"
#include "sdk/libgte.h"
#include "shared/sprite_part_command.h"
#include "dungeon/actor.h"
#include "dungeon/actor/animation.h"
#include "engine/node/allocation.h"
#include "dungeon/actor/status.h"

struct SpriteFrameState;
#include "common.h"
#include "dungeon/monster/troll/draw_segmented_motion_lines.h"
#include "dungeon/entity_spawn_variant_data.h"
#include "dungeon/monster/u_boat.h"
#include "shared/object_flags.h"

typedef struct ActorActionEffectBody {
    /* PAD: Bytes 0x00-0x93, 0x98-0x9D keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad_00[0x94];
    s16 facing;
    s16 remaining_count;
    u8 pad_98[0x6];
    s16 divisor;
} ActorActionEffectBody;



#include "records/Rec_D_80082E80.h"

/* Body of the growing particle update_growing_bouncing_effect moves: it stops at walls, rests on the ground and is
 * removed when its ticks run out or its animation ends. */
typedef struct GrowingBouncingEffectBody {
    u8 pad_00[0xE];
    s16 landed; /* set on the first contact with the ground, which also clears ticks_left */
    u8 pad_10[0x8];
    s16 ticks_left;
    u16 updates;
    u8 pad_1C[0x24];
    s32 velocity_x; /* 16.16, added to the position on every update */
    s32 velocity_y;
    s32 velocity_z;
    s32 acceleration_x; /* added to the velocity after each move */
    s32 acceleration_y;
    s32 acceleration_z;
} GrowingBouncingEffectBody;

#include "shared/object_node.h"
#include "shared/entity_height_offsets.h"
#include "shared/entity.h"

#ifndef NULL
void update_troll_behavior(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

#endif





#include "shared/slus_callbacks.h"
#include "shared/game_work.h"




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



#include "engine/scene.h"
extern s32 generate_random_value(void);
extern SignedPair16 troll_facing_effect_xy_offsets[8];
extern u8 troll_ranged_effect_direction_frames[];
extern SpritePartTexture troll_rotating_flash_sprite_source;
#include "dungeon/monster/troll_frames.h"


extern SpritePartTexture troll_tracked_attachment_sprite_source;
void D_801720B4(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite);



void update_stepped_rgb_flash(FlashLineBody *fade_state, ObjectPosition *unused_position, SpriteFrameState *sprite);
void update_normalized_gray_fade(ActorActionEffectBody *countdownState, ObjectPosition *unused_position, SpriteFrameState *sprite);
void update_saved_rgb_fade(FlashLineBody *fade, ObjectPosition *unused_position, SpriteFrameState *sprite);
void update_growing_rotating_flash(GrowingRotatingFlashBody *effect, ObjectPosition *unused_position, SpriteFrameState *visual);
void update_growing_bouncing_effect(GrowingBouncingEffectBody *effect, ObjectPosition *position, struct SpriteFrameState *sprite);
#include "dungeon/monster/troll.h"
void update_tracked_attachment_sprite(TrackedAttachmentSpriteBody *body, ObjectPosition *position, SpriteFrameState *part_state);
void * create_actor_entity(s16 spawn_flags, s32 sprite_x, s32 sprite_y, s32 initial_height);

#endif
