#ifndef TOWN_MAP_DISPLAY_FADE_G00643_H
#define TOWN_MAP_DISPLAY_FADE_G00643_H
#include "slus.h"
/* Display fade. */

#include "common.h"
#include "engine/menu.h"
#include "engine/node/registration.h"
#include "shared/object_flags.h"
#include "shared/vector.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/sprite_part_command.h"

#define S16_AT(p, o) (*(s16 *)((u8 *)(p) + (o)))

typedef struct TimedColorFadeObject {
    /* 0x00 */ s16 state;
    /* 0x02 */ u16 timer;
} TimedColorFadeObject;

/* Body advanced by decay_timed_display_object. */
typedef struct TimedDisplayDecayBody {
    /* 0x00 */ s16 state;
    /* 0x02 */ u16 timer;
    /* 0x04 */ u8 pad_04[4];
    MenuLinePanel panel;
} TimedDisplayDecayBody;

typedef struct TownBannerPositions {
    SignedPair16 text;
    SignedPair16 sprite;
} TownBannerPositions;

extern SpritePartTexture banner_decoded_glyph_buffer[];
void create_positioned_callback_object(SignedPair16 *position, void *callback, void *source);
extern u8 banner_sprite_commands[8];
extern TownBannerPositions text_banner_entry_positions;
extern TownBannerPositions minigame_banner_entry_positions;
void D_800BC290(struct TimedColorFadeObject *, s32, SpriteFrameState *);


#endif
