#ifndef TOWN_MENU_MOTION_H
#define TOWN_MENU_MOTION_H

#include "common.h"
#include "sdk/libgte_matrix.h"
#include "shared/entity.h"

struct ObjectPosition;
struct SpriteFrameState;

/* The start of every menu body that invoke_body_update updates. */
typedef struct MenuMotionBody {
    void (*update)(); /* called with the body, position and sprite; the handlers declare what they use */
} MenuMotionBody;

/* The factory installs the initializer in the first body word. The initializer
 * installs the fade update there and seeds both radii and their per-frame increments. */
typedef struct MenuRingAnimationState {
    void (*update)(struct MenuRingAnimationState *, struct ObjectPosition *);
    u8 pad_04[4];
    s16 timer;
    u8 pad_0A[6];
    s32 lit_radius, lit_radius_step;
    s32 black_radius, black_radius_step;
    s16 shade;
} MenuRingAnimationState;
struct ObjectNodeHeader;

/* DoorTransitionEffect.children supplies the vertices for two triangle outlines. */
#define DOOR_CHILD_COUNT 6 /* Create one child for each vertex of the two spinning triangles */

/* The entrance door uses this same state for its textured quad and the two
 * three-node groups transformed by its spin animation. */
typedef struct DoorTransitionEffect {
    u16 angle_x, angle_y, angle_z;
    u8 pad_06[2];
    s16 spin_scale, finished;
    s32 intensity_phase;
    s16 intensity;
    s16 brightness;
    MATRIX matrices[2];
    struct ObjectNodeHeader *children[DOOR_CHILD_COUNT];
    s16 texture_x, texture_y;
    u16 texture_width, texture_height;
    u8 pad_74[4];
    u16 half_width;
    s16 half_height;
} DoorTransitionEffect;

/* Body of the resource display object advanced by update_animation_phase_and_frame. */
typedef struct MenuAnimationPhaseObject {
    /* 0x00 */ s16 frame;
    /* 0x02 */ s16 transition;
    /* 0x04 */ u8 pad_04[2];
    /* 0x06 */ u16 strip_angle;
    /* 0x08 */ u16 strip_z_offset;
    /* 0x0A */ u8 pad_0A[2];
    /* 0x0C */ s16 resource_index;
    /* 0x0E */ u8 pad_0E[4];
    /* 0x12 */ s16 display_y_delta;
    /* 0x14 */ s16 strip_scroll_step;
    /* 0x16 */ s16 base_shade;
} MenuAnimationPhaseObject;

/* MenuAnimationPhaseObject.transition selects the scrolling behavior. */
enum StripTransition {
    STRIP_SCROLL_STEADY = 0, /* Scroll at the resource's fixed rate until the watched actor starts accelerating */
    STRIP_SCROLL_ACCELERATE = 1, /* Decrease the vertical offset and increase the scroll step up to its limit */
};

/* MenuAnimationPhaseObject.resource_index selects a strip source and the sign of its wave. */
enum StripResource {
    STRIP_WAVE_ADD = 0, /* Add the wave to the base position and advance the phase by two */
    STRIP_WAVE_SUBTRACT = 1, /* Subtract the wave and advance the phase by one */
};

void invoke_body_update(MenuMotionBody *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void update_fading_ring(MenuRingAnimationState *obj, struct ObjectPosition *center);
void update_animation_phase_and_frame(MenuAnimationPhaseObject *anim, struct ObjectPosition *unused_position);

void draw_textured_sprite_quad(struct DoorTransitionEffect *effect, struct ObjectPosition *position);
void step_door_transition_sprite(struct DoorTransitionEffect *effect, struct ObjectPosition *position,
                                 struct SpriteFrameState *unused_sprite);

/* The first update of a new fading ring: sets its growth rates, timer and radii. From the next update on,
 * update_fading_ring runs it. */
void init_fading_ring(MenuRingAnimationState *ring, struct ObjectPosition *unused_position);

#endif
