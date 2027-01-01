#ifndef SHARED_TOWN_OBJECT_H
#define SHARED_TOWN_OBJECT_H

#include "common.h"
#include "shared/entity.h"
#include "town/scene/collision.h"
#include "shared/dungeon_item_entries.h"
#include "town/map/variant_data.h"

struct SpriteSourceEntry;

/* What one direction of a town object shows. A zero word ends a list of them.
 * UNION: shared_animation of the object selects the arm. When it is set, the word is 0x10000 plus the number of a sprite
 * group, and select_sprite_entry takes the low half; when it is clear, the word is the address of the frames. */
typedef union TownAnimationSource {
    s32 group;
    struct SpriteSourceEntry *frames;
} TownAnimationSource;

/* TownObjectRecord: the body of a pooled TOWN scene object (the 0x20-byte ObjectNodeHeader of shared/object_node.h is
 * in front of it). spawn_town_entry_object allocates these nodes with alloc_list_node(0x136), installs its update
 * routine (for a callback_id with both top bits set one of town_object_callbacks[]: persons, doors, shop and map
 * objects) and seeds the shared fields below (+0x48, +0x6E, +0x70..+0x72, +0x84, +0x86, +0x93..+0x98). The other town
 * creators (create_town_effect_object 0x116, the yorozu map items 0x132, minigame and effect creators 0x136) allocate
 * the same node shape. For these flags the ObjectPosition is at node+0xDC and the SpriteFrameState at node+0xF4,
 * directly after this record at body+0xBC and body+0xD4; reach them through the header pointers, not through this
 * record. +0x48..+0x9F is used by generic town object helpers across callback sets, with one width per offset.
 * +0x00..+0x3F hold its collider; the words at +0xA0..+0xAF are the tail, with one arm for each kind of object. Most
 * have names; a few keep offset names or padding. */
/* Descriptor table a town script object reaches through TownObjectRecord.descriptor (+0x80): pointers to its
 * data entries (callbacks read entries[1] at +0x04, entries[5] at +0x14, entries[6] at +0x18, entries[8] at +0x20). */
typedef struct PersonDescriptor {
    TownAnimationSource *entries[10];
} PersonDescriptor;

struct TownObjectRecord;
struct ObjectPosition;
struct SpriteFrameState;
struct SpriteSourceEntry;
typedef void (*TownIndexedHandler)(struct TownObjectRecord *, struct ObjectPosition *, struct SpriteFrameState *);

/* A state routine. Movable objects (MovableHandlerIndex) pass the object, its collider, position and sprite, and
 * so does update_person_object; the other callers pass a person, its position and sprite. So the type has no
 * parameter list. */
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
    /* UNION: the argument of the spawn entry; spawn_town_entry_object stores it whole in value, and
     * move_inventory_item_into_town_object and create_item_object_at store 0 there. The player runs script of an object whose
     * collider.head.mode is 1 or 3, unless its spawn entry holds a resource key (run_town_object_script). A door gets no
     * mode; change_door_map reads map_change if the variant of the door (+0x96) is 0, else it chooses one of map_changes.
     * find_door_keyed_node compares the stored address with the one it is given, whatever the variant; it reads map_change for that. */
    /* 0x48 */ union TownObjectArgument {
        s32 spawn_word;
        u8 *script;
        struct InputRecord *map_change;
        struct InputRecord **map_changes;
    } creation_argument;
    /* 0x4C */ DungeonItemEntry item; /* the item a window, shop or carried object shows; event objects test its kind and subtype */
    /* 0x50 */ TownStateHandler state_callback; /* the routine run each tick */
    /* 0x54 */ TownStateHandler handler; /* the per-tick countdown routine of person objects, the landing routine of positioned sprite objects, the unlink routine of carried objects */
    /* 0x58 */ TownStateHandler *state_handlers; /* routines by state */
    /* 0x5C */ TownIndexedHandler *indexed_handlers; /* run_person_script_motion indexes this table for IDs starting at 0x16. */
    /* 0x60 */ s32 slot;
    /* 0x64 */ u16 direction_count;
    /* 0x66 */ s16 work_66; /* Per-kind work: the angle of a spinning effect and the size of the swing of its children (30, 3 less each tick); the spin speed of a mesh the player turns; the height of the rings of white points. */
    /* 0x68 */ s16 phase;
    /* 0x6A */ u16 sequence_step;
    /* 0x6C */ s16 timer;
    /* 0x6E */ u16 origin_heading; /* facing angle seeded at creation (the same town_facing_angles entry as +0x72) */
    /* 0x70 */ u8 bounds_index;
    /* 0x71 */ u8 flip_inverted;
    /* 0x72 */ s16 heading; /* current facing angle; anyone_now_ang_get reports it to scripts */
    /* 0x74 */ s16 direction_index;
    /* 0x76 */ u8 pad_76[0x2];
    /* 0x78 */ TownAnimationSource *direction_animations; /* the zero-ended animation list in use, one entry for each heading sector */
    /* UNION: a person has a table of animation lists, an event object the three sprite sources of its height bands. */
    /* 0x7C */ union {
        TownAnimationSource **lists;
        struct HeightBandValues *bands;
    } animation_tables;
    /* 0x80 */ PersonDescriptor *descriptor; /* descriptor table of the object script (TownObjectRecord spelling) */
    /* 0x84 */ s16 origin_x; /* per-kind work: original X for position queries; orbit radius for the orbiting object kind */
    /* 0x86 */ s16 origin_y; /* per-kind work: original Y for position queries; orbit angle for the orbiting object kind */
    /* 0x88 */ s16 target_x;
    /* 0x8A */ s16 target_y;
    /* 0x8C */ s16 roam_range_x;
    /* 0x8E */ s16 roam_range_y;
    /* 0x90 */ s16 work_90; /* Per-kind work: ticks a person has been on the way, up to 100; bounces left of a falling or thrown object; ticks until an effect shows or goes; index of the launch speed of an emote; the step of a door's opening, 0 when it is done. */
    /* 0x92 */ u8 animation_hold;
    /* 0x93 */ u8 shared_animation;
    /* 0x94 */ s8 state_index;
    /* 0x95 */ u8 item_slot;
    /* 0x96 */ u8 variant;
    /* 0x97 */ s8 work_97; /* Per-kind work byte: the spin step of a map particle parent and of a spinning object, the child index of particle children and random-angle effects, the radius of the four-phase animation and the white points. */
    /* 0x98 */ TownSpawnEntry *spawn_entry; /* the entry that spawned the object, or null; door and particle children share the parent's. Retiring the object clears its active byte. */
    /* 0x9C */ struct TownObjectRecord *parent; /* particle children hold the effect that spawned them */
    /* UNION: the update routine the object carries decides what these words hold. Each arm is named after the object
     * or what it does. */
    /* 0xA0 */ union {
        struct {
            /* 0xA0 */ s32 rest_height; /* the height around which the item bobs, 16.16 */
            /* 0xA4 */ u8 pad_A4[8];
            /* 0xAC */ u8 saved_active; /* the collider's active byte while the item is out of view */
        } item;
        struct {
            /* 0xA0 */ s32 previous_y; /* 16.16; the last two updates tell when the line is crossed */
            /* 0xA4 */ s32 older_y;
        } bicycle;
        struct {
            /* 0xA0 */ s32 home_x; /* 16.16 */
            /* 0xA4 */ s32 home_y;
            /* 0xA8 */ u8 pad_A8[4];
            /* 0xAC */ s32 sound_played; /* bit 0: the interaction sound was started */
        } bird;
        struct {
            /* 0xA0 */ s32 unk_A0; /* cleared at creation */
        } mother;
        struct {
            /* 0xA0 */ const s32 *mesh_indices; /* the two meshes that alternate */
        } mesh_prop;
        struct {
            /* 0xA0 */ struct SpriteSourceEntry *reset, *activate, *after_activation; /* the props that only toggle use two */
        } sprite_prop;
        struct {
            /* 0xA0 */ s32 base_height;
            /* 0xA4 */ s32 animation_index;
        } pose_prop;
        struct {
            /* 0xA0 */ s16 tile_offset_y;
            /* 0xA2 */ s16 tile_offset_x;
            /* 0xA4 */ s16 previous_state;
            /* 0xA6 */ s16 direction;
            /* 0xA8 */ u8 pad_A8[4];
            /* 0xAC */ s32 sound_played; /* bit 0: the interaction sound was started */
        } wander;
    } tail;
    /* 0xB0 */ u8 pad_B0[0xC];
} TownObjectRecord;                               /* 0xBC: ObjectPosition follows at +0xBC, SpriteFrameState at +0xD4 */

/* TownObjectRecord.bounds_index */
enum TownPersonBounds {
    TOWN_BOUNDS_STANDARD = 0,
    TOWN_BOUNDS_CHERRL = 1,
    TOWN_BOUNDS_SHIELA = 2
};

/* TownObjectRecord.sequence_step tracks progress in either timed heading turn. */
enum PersonTurnStep {
    PERSON_TURN_START = 0, /* Face the first side and start the turn timer */
    PERSON_TURN_OPPOSITE = 1, /* Wait for the timer and set the heading to half a turn */
    PERSON_TURN_OTHER_SIDE = 2, /* Wait and face the side opposite the first one */
    PERSON_TURN_RETURN = 3, /* Return to heading zero, reset the step and advance the phase */
};

/* TownObjectRecord.phase wraps after the return signal in the nearby interaction cycle. */
#define NEARBY_PHASE_MASK 3 /* Return to waiting for the outward trip after the return signal clears */

/* TownObjectRecord.phase cycles the white points through four changes in radius and height. */
enum WhitePointsPhase {
    WHITE_POINTS_EXPAND_RISE = 0, /* Increase both the ring radius and the vertical spread of the points */
    WHITE_POINTS_WIDE_FALL = 1, /* Hold the wide radius while reducing the vertical spread */
    WHITE_POINTS_CONTRACT_RISE = 2, /* Reduce the radius while increasing the vertical spread */
    WHITE_POINTS_NARROW_FALL = 3, /* Hold the narrow radius while reducing the vertical spread, then restart */
};

/* The low bit of TownObjectRecord.phase signals a trip to the linked child. */
#define NEARBY_ACTIVE_BIT 1 /* Start the outward or return trip while the parent holds an odd phase */

/* For item objects, TownObjectRecord.state_index chooses the item data and handlers. */
enum TownItemState {
    TOWN_ITEM_NO_HANDLERS = -1, /* Use a noncarryable item with no handlers and omit it from the respawn queue */
    TOWN_ITEM_STANDARD = 0, /* Use the spawn’s kind and subtype with the standard item handlers */
};

#endif
