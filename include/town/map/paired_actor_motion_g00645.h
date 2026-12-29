#ifndef TOWN_MAP_PAIRED_ACTOR_MOTION_G00645_H
#define TOWN_MAP_PAIRED_ACTOR_MOTION_G00645_H
#include "engine/node/registration.h"
#include "engine/node/allocation.h"
#include "town/map/motion_defaults_data.h"
struct SpriteFrameState;
#include "town/person/position.h"

struct SpriteFrameState;
/* In event_tori_in, two birds fly toward smaller X coordinates. Each switches between climbing and descending frames
 * every eight updates according to its vertical speed. */

#include "common.h"
#include "shared/word_blocks.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "shared/slus_callbacks.h"
#include "shared/object_links.h"
#include "shared/object_node.h"
#include "shared/entity.h"
#include "shared/town_object.h"
#include "sdk/abs.h"
#include "sdk/rand.h"


/* Each of the two child nodes stores the origin's integer coordinates and
 * on every eighth update picks its sprite sequence anew by the sign of velocity_z. */
typedef struct EventToriChildBody {
    /* PAD: Bytes 0x00-0x0B, 0x12-0x47 keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad_00[0x0C];
    u16 origin_x, origin_y, origin_z;
    u8 pad_12[0x36];
    u16 ticks;
} EventToriChildBody;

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
    /* 0x18 */ WordBlock8 motion;
    /* 0x20 */ s16 state;
    /* 0x22 */ u16 ticks;
} EventToriInBody;

/* What event_tori_in takes: the position that places its two children and sets where they stop, and three more words
 * that it copies into the parent body, where nothing reads them. */
typedef struct MotionSource {
    EventToriOriginCopy position;
    WordBlock8 motion;
} MotionSource;

#include "town/person.h"
#include "engine/node.h"
extern s32 tori_climb_sprite_entries[];
extern s32 tori_land_sprite_entries[];
extern s32 tori_standing_sprite_entries[];
extern s32 tori_takeoff_sprite_entries[];
struct ObjectPosition;
#include "town/scene.h"
#include "slus.h"
extern u8 *paired_actor_interaction_script_pointer;

struct Dst;
struct Elem;
struct ObjectNodeHeader;
extern s32 tori_downward_sprite_entries[];

extern struct SpriteSourceEntry *random_wander_direction_sprite_sources[4];

#endif
