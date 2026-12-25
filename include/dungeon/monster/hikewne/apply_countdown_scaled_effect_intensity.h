#ifndef MODULE_DUNGEON_OVL_9950E8_H
#define MODULE_DUNGEON_OVL_9950E8_H

#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_moving_views.h"
#include "shared/object_flags.h"
#include "engine/node.h"
#include "engine/node/allocation.h"

/* These four color updates divide the remaining ticks by the original
 * duration. Both values are signed halfwords in the node body. */
typedef struct HikewneCountdownBody {
    u8 pad_00[0x96];
    s16 ticks_left;
    u8 pad_98[0x12];
    s16 duration;
} HikewneCountdownBody;

/* The template effect follows its source transform as the sprite expands and fades. */
typedef struct HikewneExpandingFadeBody {
    /* PAD: Bytes 0x00-0x95, 0x98-0xA9, 0xAC-0xAF keep the body layout.
     * Nothing uses them after the node is cleared. Observed from creation to removal. */
    u8 pad_00[0x96];
    u16 ticks_left;
    u8 pad_98[0x12];
    s16 duration;
    u8 pad_AC[0x4];
    ObjectPosition *source_position;
} HikewneExpandingFadeBody;




/* Copy the source transform, advance and fade the effect, and flag completion when its timer expires. */
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/game_work.h"
#include "shared/object_links.h"
#include "shared/entity.h"


#include "engine/graphics/select_sprite_entry_api.h"
void grow_and_fade_tracking_sprite(HikewneExpandingFadeBody *effect, ObjectPosition *transform, SpriteFrameState *render_state);
extern u8 hikewne_tracking_fade_direction_frames[8];




/* Creates an effect from a sprite template and sets its directional frame and position. */
#endif
