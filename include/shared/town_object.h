#ifndef SHARED_TOWN_OBJECT_H
#define SHARED_TOWN_OBJECT_H

#include "common.h"
#include "shared/entity.h"
#include "town/scene/collision.h"
#include "shared/dungeon_item_entries.h"
#include "town/map/variant_data.h"

/* TownObjectRecord: the body of a pooled TOWN scene object (the 0x20-byte ObjectNodeHeader of
 * shared/object_node.h is in front of it). spawn_town_entry_object allocates these nodes with
 * allocate_list_node(0x136), installs one of town_object_callbacks[] (persons, doors, shop and map objects)
 * and seeds the shared fields below (+0x48, +0x6E, +0x70..+0x72, +0x84, +0x86, +0x93..+0x98). The other town
 * creators (create_town_effect_object 0x116, the yorozu map items 0x132, minigame and effect creators 0x136)
 * allocate the same node shape.
 * For these flags the ObjectPosition is at node+0xDC and the SpriteFrameState at node+0xF4, directly after
 * this record at body+0xBC and body+0xD4; reach them through the header pointers, not through this record.
 * +0x48..+0x9F is used by generic town object helpers across callback sets, with one width per offset.
 * +0x00..+0x47 and +0xA0..+0xBB are work words of each callback, whose widths differ between callback sets.
 * Some have names (player_facing, scene_mode, angle, carried_object, the move target); the others keep offset
 * names or padding. */
/* Descriptor table a town script object reaches through TownObjectRecord.descriptor (+0x80): pointers to its
 * data entries (callbacks read entries[1] at +0x04, entries[5] at +0x14, entries[6] at +0x18, entries[8] at +0x20). */
typedef struct PersonDescriptor {
    s32 *entries[10];
} PersonDescriptor;

struct TownObjectRecord;
struct ObjectPosition;
struct SpriteFrameState;
typedef void (*TownIndexedHandler)(struct TownObjectRecord *, struct ObjectPosition *, struct SpriteFrameState *);

/* A state routine. Movable objects (MovableHandlerIndex) pass the object, its collider, position and sprite;
 * persons pass the object, position and sprite, so the type has no parameter list. */
typedef void (*TownStateHandler)();

/* The slots of a movable object's state_handlers. */
enum MovableHandlerIndex {
    MOVABLE_TOUCHED = 0, /* run on contact with the player's collider */
    MOVABLE_LANDED = 1, /* run on reaching the ground or the top of another collider */
    MOVABLE_INTERACTION = 2, /* 2 to 5 follow the player's current action while the object is carried */
    MOVABLE_TIMED_STATE = 3,
    MOVABLE_OTHER_ACTION = 4,
    MOVABLE_INPUT_MOTION = 5,
    MOVABLE_AIRBORNE = 6 /* run while the player is in the air on top of the object */
};

typedef struct TownObjectRecord {
    /* 0x00 */ MovingCollider collider; /* its place in the collider ring, then the contact state of each face */
    /* 0x40 */ u8 pad_40[0x8];
    /* 0x48 */ s32 creation_argument; /* creation argument word stored by spawn_town_entry_object */
    /* 0x4C */ DungeonItemEntry item; /* the item a window, shop or carried object shows; event objects test its kind and subtype */
    /* 0x50 */ TownStateHandler state_callback; /* the routine run each tick */
    /* 0x54 */ TownStateHandler handler; /* the per-tick countdown routine of person objects, the landing routine of positioned sprite objects, the unlink routine of carried objects */
    /* 0x58 */ TownStateHandler *state_handlers; /* routines by state */
    /* 0x5C */ TownIndexedHandler *indexed_handlers; /* dispatch_record_handler indexes this table for IDs starting at 0x16. */
    /* 0x60 */ s32 slot;
    /* 0x64 */ u16 direction_count;
    /* 0x66 */ s16 unk_66; /* Particle angle, spin speed, or map-state table index, depending on the handler. */
    /* 0x68 */ s16 phase;
    /* 0x6A */ u16 sequence_step;
    /* 0x6C */ s16 timer;
    /* 0x6E */ u16 origin_heading; /* facing angle seeded at creation (the same town_facing_angles entry as +0x72) */
    /* 0x70 */ u8 bounds_index;
    /* 0x71 */ u8 flip_inverted;
    /* 0x72 */ s16 heading; /* current facing angle; anyone_now_ang_get reports it to scripts */
    /* 0x74 */ u16 direction_index;
    /* 0x76 */ u8 pad_76[0x2];
    /* 0x78 */ s32 * direction_animations;
    /* 0x7C */ union { s32 ** as_pps32; void * as_pv; } animation_tables;
    /* 0x80 */ PersonDescriptor *descriptor; /* descriptor table of the object script (TownObjectRecord spelling) */
    /* 0x84 */ s16 origin_x; /* per-kind work: original X for position queries; orbit radius for the orbiting object kind */
    /* 0x86 */ s16 origin_y; /* per-kind work: original Y for position queries; orbit angle for the orbiting object kind */
    /* 0x88 */ s16 target_x;
    /* 0x8A */ s16 target_y;
    /* 0x8C */ s16 roam_range_x;
    /* 0x8E */ s16 roam_range_y;
    /* 0x90 */ s16 unk_90;
    /* 0x92 */ u8 animation_hold;
    /* 0x93 */ u8 shared_animation;
    /* 0x94 */ s8 state_index;
    /* 0x95 */ u8 item_slot;
    /* 0x96 */ u8 variant;
    /* 0x97 */ s8 work_97; /* Per-kind work byte: the spin step of a map particle parent and of a spinning object, the child index of particle children and random-angle effects, the radius of the four-phase animation and the white points. */
    /* 0x98 */ TownSpawnEntry *spawn_entry; /* the entry that spawned the object, or null; door and particle children share the parent's. Retiring the object clears its active byte. */
    /* 0x9C */ struct TownObjectRecord *parent; /* particle children hold the effect that spawned them */
    /* 0xA0 */ s32 unk_A0;
    /* 0xA4 */ s32 unk_A4;
    /* 0xA8 */ s32 unk_A8;
    /* 0xAC */ s32 unk_AC;
    /* 0xB0 */ u8 pad_B0[0xC];
} TownObjectRecord;                               /* 0xBC: ObjectPosition follows at +0xBC, SpriteFrameState at +0xD4 */

#endif
