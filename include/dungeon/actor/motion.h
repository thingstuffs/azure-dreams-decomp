#ifndef DUNGEON_ACTOR_MOTION_H
#define DUNGEON_ACTOR_MOTION_H
struct ActorRecord;
struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;

#include "common.h"
#include "shared/dungeon_trail_views.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/actor/callback.h"

typedef struct RisingLandingEffectBody {
    /* PAD: Bytes 0x04-0x47, 0x4A-0x4B, 0x4E-0x4F keep the body layout. No use after node clearing in source or traces. */
    void *owner;
    u8 pad_04[0x44];
    u16 timer;
    u8 pad_4A[2];
    u16 state;
} RisingLandingEffectBody;


void begin_pushed_actor_move(ActorRecord *state_in, ObjectPosition *unused, SpriteFrameState *sprite, ActorRecord *actor_in);
s32 begin_ready_actor_directional_action(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, u8 *direction_frames);
void begin_actor_move_to_target_facing(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void resolve_actor_turn_status(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *state);

void update_airborne_actor_motion(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);

struct ActorHopState;
struct ActorHopMotion;
struct ActorHopParams;
struct ActorHopExtra;

void update_actor_facing_and_lifecycle(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *part);
void update_rising_landing_effect(RisingLandingEffectBody *effect, ObjectPosition *motion, SpriteFrameState *sprite);

s32 interpolate_actor_to_terrain_tile(ActorRecord *state, ObjectPosition *motion, SpriteFrameState *tile, ActorRecord *height);
void run_terrain_tile_interpolation(ActorRecord *owner, ObjectPosition *motion, SpriteFrameState *tile, ActorRecord *height);

struct CallbackOwner;
struct Rec_D_80082E80;
s32 update_actor_transform_from_parent(struct ActorRecord *state, ObjectPosition *position, struct SpriteFrameState *sprite, ActorRecord *actor);


s32 update_actor_hop_and_shrink(struct ActorRecord *animation, struct ObjectPosition *motion, SpriteFrameState *scale, struct ActorRecord *render);

s32 update_actor_movement_to_tile(ActorRecord *move_state, struct ObjectPosition *motion, void *target_tile, ActorRecord *actor);
struct S_800D9884_0;
void update_actor_target_after_check(ActorRecord *state, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *target);


/* Creators initialize eight 8-byte trail samples at work +0x24; callbacks
 * consume the first seven. Motion and brightness fields retain their signed
 * and unsigned access widths. */
typedef union TrailHalf { s16 s; u16 u; u8 byte; } TrailHalf;
/* UNION: update_position_history_and_shading adds to a coordinate's fixed-point value and then stores and
 * reads the whole-unit halfword of the same coordinate; create_linked_graphic_chain writes the values its
 * callback reads as halves. */
typedef union TrailCoord {
    s32 value;
    struct { u16 fraction; TrailHalf whole; } parts;
} TrailCoord;
typedef struct TrailVector { TrailCoord x, y, z; } TrailVector;
typedef struct ActorTrailWork {
    /* 0x00 */ TrailVector *target;
    /* 0x04 */ ActorRecord *owner;
    /* 0x08 */ ObjectNodeHeader *follow;
    /* 0x0C */ TrailVector position;
    /* 0x18 */ TrailVector previous;
    /* 0x24 */ DungeonVertex history[8];
    /* 0x64 */ TrailHalf state, timer;
    /* 0x68 */ u16 ticks;
    /* 0x6A */ TrailHalf brightness;
    u8 pad_6C[2];
    /* 0x6E */ TrailHalf shade_offset;
} ActorTrailWork;

/* The linked graphic chain shares the trail history and stores its own effect option. */
typedef struct LinkedGraphicTrailBody {
    ActorTrailWork trail;
    u8 pad_70[2];
    s16 effect_option;
} LinkedGraphicTrailBody;

void *create_six_trailing_effects(s16 x, s16 y, s16 z, SpriteFrameState *source);

void update_actor_commands_and_facing(ActorRecord *actor, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor_data);

/* Owner declarations appended by tools/headers (append-only; the lines above are hand-kept). */
s32 update_linked_actor_motion(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

extern ActorActionHandler actor_brightness_callbacks[];
extern ActorActionHandler actor_facing_callbacks[];

#endif
