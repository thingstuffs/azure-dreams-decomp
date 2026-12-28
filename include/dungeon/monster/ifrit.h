#ifndef DUNGEON_MONSTER_IFRIT_H
#define DUNGEON_MONSTER_IFRIT_H
struct ObjectPosition;
struct SpriteFrameState;
struct ActorImpactEffectBody;

#include "common.h"
#include "sdk/libgte_matrix.h"
#include "sdk/libgpu_types.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

/* Timer and color delta stored in an Ifrit impact particle body. */
typedef struct ActorImpactEffectBody {
    /* PAD: Bytes 0x00-0x95, 0x98-0xA3 keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad_00[0x96];
    s16 lifetime;
    u8 pad_98[0xC];
    s32 color_step;
} ActorImpactEffectBody;

/* The strip renderer uses the origin and the upper halves of the moving profile. */
typedef struct IfritStripEffectBody {
    SVECTOR origin;
    Fixed1616 pinch_offset;
    Fixed1616 profile_peak;
    s32 profile_velocity;
    s32 profile_accel;
    s16 remaining_ticks;
} IfritStripEffectBody;

void update_ifrit_strip_peak_and_pinch(IfritStripEffectBody *body);

/* Monster-owned imports; preserve their registered declaration contracts. */
/* The texture rectangles of the defeat picture and of the flame strips. */
extern const RECT ifrit_texture_rects[2];
extern u8 ifrit_direction_frames[];



void update_ifrit_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

/* Callback entry points. */
s32 render_linked_textured_strips(IfritStripEffectBody *item_data, struct ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite);
void tick_object_motion_and_expire(struct ActorImpactEffectBody *object_data, ObjectPosition *motion, SpriteFrameState *sprite);

void update_sleeping_ifrit(ActorRecord *body, ObjectPosition *position, SpriteFrameState *in_sprite, ActorRecord *in_actor);

void update_ifrit_spell_cast(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);


extern u8 ifrit_attack_direction_frames[];
extern u8 ifrit_defeat_direction_frames[];
extern u8 ifrit_spell_finish_direction_frames[];
#include "dungeon/monster/turn_dispatch.h"

/* The spawner stands once in each load slot. */
struct ActorRecord *spawn_ifrit_slot_a(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);
struct ActorRecord *spawn_ifrit_slot_c(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);
struct ActorRecord *spawn_ifrit_slot_d(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);
struct ActorRecord *spawn_ifrit_slot_f(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);
struct ActorRecord *spawn_ifrit(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);

/* ActorRecord.action_state_flags of this monster. */
#define IFRIT_IMPACT_SPARKS 0x8000 /* sparks are made on each update, from the release until the action timer runs out */

#endif
