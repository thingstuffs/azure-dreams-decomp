#ifndef DUNGEON_OVL_18C4828_H
#define DUNGEON_OVL_18C4828_H
#include "dungeon/effect/sprite/fading_entries.h"
struct ObjectPosition;
#include "common.h"
#include "dungeon/effect/sprite/ribbon_entries.h"
#include "shared/sprite_frame_state.h"
#include "m2c_compat.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "records/Rec_D_80082E80.h"
#include "sdk/libgte.h"
#include "dungeon/effect.h"
#include "dungeon/effect/orbit_ring_spell.h"

/* Applies a flag-adjusted stat increase to an eligible target and updates its state. */

/* Creates and initializes an object with the supplied data and coordinates. */
/* Increment the object counter and pass the low 32 bits of the value to the helper. */
#ifndef NULL
#define NULL 0
#endif

typedef struct Row_818A4A64_S_818A4A64_2 {
    u8 pad_00[0x2];
    u16 unk_02;
    u8 pad_04[0x2];
    u16 unk_06;
    u8 pad_08[0x2];
    u16 unk_0A;
} Row_818A4A64_S_818A4A64_2;

/* Creates an object, initializes its rendering state, and copies its position. */

/* Body of the gray sprite create_random_radial_effect places around the orbit ring spell: the spell it counts
 * updates in, the height offset and its per-update step, and the centre and base height it moves around. */
typedef struct RadialRingSpriteBody {
    struct OrbitRingSpell *spell;
    u16 height;
    u16 height_step;
    u16 center_x;
    u16 center_y;
    u16 base_z;
} RadialRingSpriteBody;

/* Advance the height offset, randomize position on wrap, and update the object. */




/* Create a sprite effect at a random offset from the supplied position. */
/* Increment the object counter and store a random remainder modulo 4096 in the target. */


/* Creates an object at the supplied position with a randomized rotation. */
#include "dungeon/effect/screen.h"
#include "sdk/rand.h"
#include "dungeon/system.h"
s32 register_node(ObjectNodeHeader *, void *);
extern u8 coordinate_effect_sprite_data[];
#include "shared/sprite_source.h"
extern u8 randomly_rotated_effect_sprite_commands[];
void apply_small_random_value_gain(ActorRecord *target, s32 effect_param, ActorRecord *record);
void animate_randomly_rotated_sprite(struct OrbitRingSpell **source_ref, struct ObjectPosition *unused,
                   SpriteFrameState *target);
void *create_coordinate_sprite_effect(struct OrbitRingSpell *owner, ObjectPosition *source_coords);
void advance_counted_sprite_animation(void **object_ref, long long value);
void *create_black_animated_sprite(s32 context_value, Row_818A4A64_S_818A4A64_2 *initial_position);
void cycle_sprite_height_and_position(RadialRingSpriteBody *ring, ObjectPosition *position, SpriteFrameState *object);
ObjectNodeHeader *create_random_radial_effect(struct OrbitRingSpell *owner, ObjectPosition *origin, s16 effect_param, s16 frame_index);
ObjectNodeHeader *create_randomly_rotated_effect(struct OrbitRingSpell *owner, ObjectPosition *spawn_position);
#endif
