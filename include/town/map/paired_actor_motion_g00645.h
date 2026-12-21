#ifndef TOWN_MAP_PAIRED_ACTOR_MOTION_G00645_H
#define TOWN_MAP_PAIRED_ACTOR_MOTION_G00645_H
#include "engine/node/registration.h"
#include "engine/node/allocation.h"
#include "town/map/motion_defaults_data.h"
struct SpriteFrameState;
#include "town/person/position.h"

struct SpriteFrameState;
/* Paired actor motion. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - PD:town/engine:800D20CC, PD:town/engine:800E9E14, PD:town/engine:800E9E34, PD:town/engine:800E9E7C. */

#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "records/Rec_D_80082D58.h"
#include "records/Rec_D_80082E80.h"
#include "shared/slus_callbacks.h"
#include "shared/object_links.h"
#include "shared/object_node.h"
#include "shared/entity.h"
#include "shared/town_object.h"
#include "sdk/abs.h"
#include "sdk/rand.h"


/* Each of the two child nodes stores the origin's integer coordinates and
 * advances its animation on the eighth tick. */
typedef struct EventToriChildBody {
    /* PAD: Bytes 0x00-0x0B, 0x12-0x47 keep the body layout. No use after node clearing in source or traces. */
    u8 pad_00[0x0C];
    u16 origin_x, origin_y, origin_z;
    u8 pad_12[0x36];
    u16 counter;
} EventToriChildBody;

typedef struct {
    s32 words[4];
} Copy16;

typedef struct {
    s32 words[2];
} Copy8;

/* The event copies these four words together. Its child setup also reads
 * the integer halves and complete words of the first three coordinates. */
typedef struct EventToriOriginCopy {
    Fixed1616 x, y, z;
    s32 fourth_word;
} EventToriOriginCopy;

/* Parent body coordinating the two linked motions in the event_tori_in effect. */
typedef struct EventToriInBody {
    /* 0x00 */ ObjectPosition *child_positions[2];
    /* 0x08 */ EventToriOriginCopy position;
    /* 0x18 */ Copy8 motion;
    /* 0x20 */ s16 state;
    /* 0x22 */ u16 ticks;
} EventToriInBody;

typedef struct LinkedMotionObject {
    u8 pad_00[0x10];
    u8 pad_10[0x4];
    u8 pad_14[0x14];
    Copy16 position;
    Copy8 motion;
} LinkedMotionObject;

typedef struct MotionSource {
    EventToriOriginCopy position;
    Copy8 motion;
} MotionSource;

/* arg1 in update_randomized_actor_movement */
#include "town/person.h"
#include "engine/node.h"
extern s32 tori_descend_sprite_entries[];
extern s32 tori_land_sprite_entries[];
extern s32 paired_actor_sprite_entries[];
extern s32 tori_takeoff_sprite_entries[];
struct ObjectPosition;
#include "town/scene.h"
#include "slus.h"
extern s32 paired_actor_interaction_script_pointer;

struct Dst;
struct Elem;
struct ObjectNodeHeader;
extern s32 tori_ascend_sprite_entries[];

extern struct SpriteSourceEntry *random_wander_direction_sprite_sources[4];

#endif
