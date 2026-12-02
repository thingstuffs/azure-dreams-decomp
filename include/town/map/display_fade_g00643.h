#ifndef TOWN_MAP_DISPLAY_FADE_G00643_H
#define TOWN_MAP_DISPLAY_FADE_G00643_H
/* Display fade. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_800BEA7C, PD:town/engine:80111FB0. */

#include "common.h"
#include "engine/node/registration.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"

#define S16_AT(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define S32_AT(p, o) (*(s32 *)((u8 *)(p) + (o)))

typedef struct TimedColorFadeObject {
    /* 0x00 */ s16 state;
    /* 0x02 */ union { u16 u; s16 s; } timer;
} TimedColorFadeObject;

/* Body advanced by decay_timed_display_object. */
typedef struct TimedDisplayDecayBody {
    /* 0x00 */ s16 state;
    /* 0x02 */ union { u16 u; s16 s; } timer;
    /* 0x04 */ u8 pad_04[4];
    /* 0x08 */ s32 decay_value; /* the panel colour, dimmed each tick */
    /* 0x0C */ s16 position_y; /* 0x0C..0x12, 0x16: the panel the registered drawer reads (the frontend's SettingsSyncObjectBody fills the same fields) */
    /* 0x0E */ s16 position_delta;
    /* 0x10 */ s16 width;
    /* 0x12 */ s16 height;
    /* 0x14 */ s16 completion_state;
    /* 0x16 */ u16 flags;
} TimedDisplayDecayBody;

/* arg0 in fade_timed_color_object */

/* arg0 in fade_timed_color_object */

typedef struct {
    u32 word0;
    u32 word4;
} __attribute__((packed)) Copy8;

/* arg2 in fade_timed_color_object */
extern void noop_release_notification(void *); /* Unprototyped: uses the value as a pointer where the definition has an integer (or the reverse) */
extern u8 banner_decoded_glyph_buffer[8];
extern void noop_display_setup_hook(void);
extern void create_positioned_callback_object(void *position, void *object_value, void *data_value);
extern s32 display_registration_tag;
extern u8 banner_sprite_commands[8];
extern Copy8 text_banner_entry_positions;
extern u8 D_800BC290[8];

/* Functions defined in this translation unit. */
void fade_timed_color_object(TimedColorFadeObject *fade_state, s32 unused, SpriteFrameState *visual);
void decay_timed_display_object(TimedDisplayDecayBody *object);

#endif
